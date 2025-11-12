#include <Adafruit_SSD1306.h>
#include "./explosion_image.h"
#include <Esp.h>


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


#define MODE_BUTTON_GPIO D4
#define PRIMARY_BUTTON_GPIO D7
#define PIR_SENSOR_GPIO D2
#define IGNITION_GPIO D1
#define BATTERY_CHARGE_GPIO A0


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

int state = GRENADE_STATE_NORMAL;

int mode_button_timeout_ms_left = true;
int primary_button_timeout_ms_left = true;

Adafruit_SSD1306 *display;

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
    // DEPRECATED
    // case GRENADE_MODE_COLLISION:
    // 	strcpy(modeName, "Collision");
    // 	break;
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

  digitalWrite(IGNITION_GPIO, HIGH);

  delay(1000);

  digitalWrite(IGNITION_GPIO, LOW);

  render();
}

void IRAM_ATTR on_mode_change() {
  Serial.println("Mode change");
  if (mode_button_timeout_ms_left != 0) {
    return;
  }

  mode_button_timeout_ms_left = 100;

  mode = (mode + 1) % 2;
  state = GRENADE_STATE_MODE_CHANGED;
}

void IRAM_ATTR on_primary_button_click() {
  Serial.println("Primary button click");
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

void IRAM_ATTR on_PIR() {
  Serial.println("PIR");

  if (mode == GRENADE_MODE_MOTION && state == GRENADE_STATE_ARMED) {
    state = GRENADE_STATE_SHOULD_EXPLODE;
  }
}

void setup_sensors() {
  pinMode(PRIMARY_BUTTON_GPIO, INPUT_PULLUP);
  pinMode(MODE_BUTTON_GPIO, INPUT_PULLUP);
  pinMode(PIR_SENSOR_GPIO, INPUT);

  attachInterrupt(digitalPinToInterrupt(PRIMARY_BUTTON_GPIO), on_primary_button_click, FALLING);
  attachInterrupt(digitalPinToInterrupt(MODE_BUTTON_GPIO), on_mode_change, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIR_SENSOR_GPIO), on_PIR, RISING);
}

int ms_since_render = 0;


void setup() {
  Serial.begin(115200);
  Serial.println("Hello");

  display = new Adafruit_SSD1306(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
  Wire.begin(OLED_SDA, OLED_SCL);
  display->begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  setup_sensors();
  pinMode(BATTERY_CHARGE_GPIO, INPUT_PULLUP);
  analogReference(DEFAULT);
  pinMode(IGNITION_GPIO, OUTPUT);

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

  if (ms_since_render >= 10000) {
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
}