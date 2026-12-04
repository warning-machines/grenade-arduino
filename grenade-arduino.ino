#include <Servo.h>
#include <Adafruit_SSD1306.h>
#include <Esp.h>

volatile int explosionTimeout = 0;
int ms_since_render = 0;

#define dt_ms 30;

#define SCREEN_WIDTH 128  // OLED display width, in pixels
#define SCREEN_HEIGHT 64  // OLED display height, in pixels


// https://randomnerdtutorials.com/esp8266-pinout-reference-gpios/
#define D0 16
#define D1 5
#define D2 4
#define D3 0
#define D4 2
#define D5 14
#define D6 12
#define D7 13
#define D8 15
#define RX 3
#define TX 1


#define OLED_RESET -1        // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C  // If not work please scan the bus
#define OLED_SDA D5
#define OLED_SCL D6


#define PIR_SENSOR_GPIO D2
#define BATTERY_CHARGE_GPIO A0
#define POWER_BUTTON_GPIO D7
#define PRIMARY_BUTTON_GPIO D1
#define MODE_BUTTON_GPIO D3
#define POWER_GPIO D4


// 0 - Pull the safety pin off and let the handle move and after 3 seconds it will explode
// 1 - Explodes the moment it hits the ground
// 2 - PIR activated

#define GRENADE_MODE_TIMER 0
#define GRENADE_MODE_MOTION 1

//Deprecated
//#define GRENADE_MODE_COLLISION 2
int mode = GRENADE_MODE_TIMER;

#define GRENADE_STATE_NORMAL 0
#define GRENADE_STATE_COUNTDOWN 1
#define GRENADE_STATE_SHOULD_EXPLODE 2
#define GRENADE_STATE_MODE_CHANGED 4
#define GRENADE_STATE_PIR_COUNTDOWN 5
#define GRENADE_STATE_ARMED 6
#define GRENADE_STATE_TURN_OFF_COUNTDOWN 7
// #define GRENADE_STATE_TURNED_OFF 8

int state = GRENADE_STATE_NORMAL;

volatile int mode_button_timeout_ms_left = 0;
volatile int primary_button_timeout_ms_left = 0;
volatile int power_button_timeout_ms_left = 0;

Adafruit_SSD1306 *display;
Servo servo;

double get_charge() {
  double charge = ((double)analogRead(BATTERY_CHARGE_GPIO)) / 1024 * 3.3 * 2;
  Serial.print("Charge: ");
  Serial.println(analogRead(BATTERY_CHARGE_GPIO));
  return charge;
}

int get_charge_percent(double charge_volts) {
  return round((charge_volts - 3.6) / (4.1 - 3.6) * 10) * 10;
}

void render_armed() {
  display->clearDisplay();
  display->setCursor(0, 0);
  display->println("Motion sensor");
  display->println("armed");
  display->display();
}



const char* get_state_name() {
  switch (state) {
    case GRENADE_STATE_NORMAL:
      return "NORMAL";

    case GRENADE_STATE_COUNTDOWN:
      return "COUNTDOWN";

    case GRENADE_STATE_SHOULD_EXPLODE:
      return "SHOULD_EXPLODE";

    case GRENADE_STATE_MODE_CHANGED:
      return "MODE_CHANGED";

    case GRENADE_STATE_PIR_COUNTDOWN:
      return "PIR_COUNTDOWN";

    case GRENADE_STATE_ARMED:
      return "ARMED";

    case GRENADE_STATE_TURN_OFF_COUNTDOWN:
      return "TURN_OFF_COUNTDOWN";

    // case GRENADE_STATE_TURNED_OFF:
    //   return "TURNED_OFF";

    default:
      return "UNKNOWN";
  }
}


void render() {
  if(state == GRENADE_STATE_ARMED) {
    render_armed();
    return;
  }

  char modeName[20] = "";

  switch (mode) {
    case GRENADE_MODE_TIMER:
      strcpy(modeName, "Timer");
      break;
    case GRENADE_MODE_MOTION:
      strcpy(modeName, "Motion");
      break;
  }

  display->clearDisplay();
  display->setTextSize(1);
  display->setTextColor(SSD1306_WHITE);
  display->setCursor(0, 0);

  char text[30];
  sprintf(text, "Mode: %s", modeName);

  display->println("Grenade V1.0");
  display->println(text);
  sprintf(text, "Charge: %d%%", get_charge_percent(get_charge()));
  display->println(text);
  sprintf(text, "State: %s", get_state_name());
  display->println(text);
  display->display();
}

void count_down() {
  display->clearDisplay();

  for (int counter = 3; counter > 0; counter--) {
    display->clearDisplay();
    display->setCursor(60, 28);
    display->println(counter);
    display->display();
    delay(1000);
    if (state != GRENADE_STATE_COUNTDOWN && state != GRENADE_STATE_PIR_COUNTDOWN) {
      return;
    }
  }
}

void explode() {
  display->clearDisplay();
  display->println("Boom!");
  //display->drawBitmap(32, 0, explosion_image, 64, 64, SSD1306_WHITE);
  display->display();

  state = GRENADE_STATE_NORMAL;

  servo.attach(4);
  servo.write(0);
  delay(1000);
  servo.write(170);
  delay(1000);
  servo.detach();

  render();
}


void IRAM_ATTR on_PIR() {
  Serial.println("PIR");

  if (mode == GRENADE_MODE_MOTION && state == GRENADE_STATE_ARMED) {
    state = GRENADE_STATE_SHOULD_EXPLODE;
  }
}


void IRAM_ATTR onPowerButton() {
  if(digitalRead(POWER_BUTTON_GPIO) == HIGH) {
    return;
  }

  if(power_button_timeout_ms_left != 0) {
    return;
  }

  power_button_timeout_ms_left = 100;

  state = GRENADE_STATE_TURN_OFF_COUNTDOWN;
}

void IRAM_ATTR onActivationButton() {
  if(digitalRead(PRIMARY_BUTTON_GPIO) == HIGH) {
    return;
  }

  if (primary_button_timeout_ms_left != 0) {
    return;
  }

  primary_button_timeout_ms_left = 100;

  if (mode == GRENADE_MODE_TIMER) {
    state = GRENADE_STATE_COUNTDOWN;
    return;
  }

  if (mode == GRENADE_MODE_MOTION) {
    state = GRENADE_STATE_PIR_COUNTDOWN;
    return;
  }
}

void IRAM_ATTR onModeButton() {
  if(digitalRead(MODE_BUTTON_GPIO) == HIGH) {
    return;
  }

  Serial.println("Mode change");
  if (mode_button_timeout_ms_left != 0) {
    return;
  }

  mode_button_timeout_ms_left = 100;

  mode = (mode + 1) % 2;
  state = GRENADE_STATE_MODE_CHANGED;
}

void powerUp() {
  pinMode(POWER_BUTTON_GPIO, INPUT_PULLUP);
  pinMode(POWER_GPIO, OUTPUT);
  digitalWrite(POWER_GPIO, HIGH);

  delay(1000);

  if(digitalRead(POWER_BUTTON_GPIO) == HIGH) {
    digitalWrite(POWER_GPIO, LOW);
  }
}

void setup_sensors() {
  pinMode(POWER_BUTTON_GPIO, INPUT_PULLUP);
  pinMode(PRIMARY_BUTTON_GPIO, INPUT_PULLUP);
  pinMode(MODE_BUTTON_GPIO, INPUT_PULLUP);

  pinMode(PIR_SENSOR_GPIO, INPUT);

  attachInterrupt(digitalPinToInterrupt(PIR_SENSOR_GPIO), on_PIR, RISING);

  attachInterrupt(
    digitalPinToInterrupt(POWER_BUTTON_GPIO),
    onPowerButton,
    CHANGE
  );
  
  attachInterrupt(
    digitalPinToInterrupt(PRIMARY_BUTTON_GPIO),
    onActivationButton,
    CHANGE
  );

  attachInterrupt(
    digitalPinToInterrupt(MODE_BUTTON_GPIO),
    onModeButton,
    CHANGE
  );
}

void setup() {
  Serial.begin(115200);
  Serial.println("Hello");
  powerUp();

  display = new Adafruit_SSD1306(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
  Wire.begin(OLED_SDA, OLED_SCL);
  display->begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  setup_sensors();
  pinMode(BATTERY_CHARGE_GPIO, INPUT_PULLUP);
  analogReference(DEFAULT);

  display->clearDisplay();
  display->setTextSize(1);
  display->setTextColor(SSD1306_WHITE);
  display->setCursor(0, 0);
  display->println("Hello");
  display->display();

  Serial.println("Hello");

  delay(1000);

  render();
}


void loop() {
  switch (state) {
    case GRENADE_STATE_TURN_OFF_COUNTDOWN: {
      Serial.println("GRENADE_STATE_TURN_OFF_COUNTDOWN");
      delay(1000);
      if(digitalRead(POWER_BUTTON_GPIO) == HIGH) {
        state = GRENADE_STATE_NORMAL;
        break;
      }

      // TODO: Log "power off". Turn the screen off. Then:
      digitalWrite(POWER_GPIO, LOW);
      break;
    }
    // case GRENADE_STATE_TURNED_OFF:
    //   {
    //     Serial.println("GRENADE_STATE_TURNED_OFF");
    //     if(digitalRead(POWER_BUTTON_GPIO) == HIGH) {
    //       Serial.println("Power off");
          
    //       delay(100000);
    //     }
    //     break;
    //   }
    case GRENADE_STATE_COUNTDOWN:
      {
        count_down();
        if (state == GRENADE_STATE_COUNTDOWN) {
          explode();
        }
        break;
      }
    case GRENADE_STATE_PIR_COUNTDOWN:
      {
        count_down();
        if (state == GRENADE_STATE_PIR_COUNTDOWN) {
          state = GRENADE_STATE_ARMED;
          render();
        }
        break;
      }
    case GRENADE_STATE_SHOULD_EXPLODE:
      {
        explode();
        break;
      }
    case GRENADE_STATE_MODE_CHANGED:
      {
        render();
        state = GRENADE_STATE_NORMAL;
        break;
      }
  }

  delay(30);
  ms_since_render += 30;

  if (ms_since_render >= 200) {
    ms_since_render = 0;
    render();
  }

  primary_button_timeout_ms_left -= 30;
  if (primary_button_timeout_ms_left < 0) {
    primary_button_timeout_ms_left = 0;
  }

  mode_button_timeout_ms_left -= 30;
  if (mode_button_timeout_ms_left < 0) {
    mode_button_timeout_ms_left = 0;
  }

  power_button_timeout_ms_left -= 30;
  if (power_button_timeout_ms_left < 0) {
    power_button_timeout_ms_left = 0;
  }
}


