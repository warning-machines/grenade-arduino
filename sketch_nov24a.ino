#include <Servo.h>
#define POWER_BUTTON_PIN 13       // D7 on HW-364A
#define ACTIVATION_BUTTON_PIN 5   // D1 on HW-364A
#define MODE_BUTTON_PIN 0         // D3 on HW-364A

volatile bool ignoreButtonPress = false;
volatile int explosionTriggerTime = -1;
volatile bool isTurnedOff = false;

void IRAM_ATTR onTimer() {
  ignoreButtonPress = false;

  if(digitalRead(POWER_BUTTON_PIN) == HIGH) {
    return;
  }

  // Log "power off". Turn the screen off. Then:
  isTurnedOff = true;
}

void IRAM_ATTR onPowerButton() {
  if(digitalRead(POWER_BUTTON_PIN) == HIGH) {
    return;
  }

  if(ignoreButtonPress) {
    return;
  }

  Serial.println("Power button pressed");
  ignoreButtonPress = true;

  
  // 80 MHz
  // 16 Hz / tick
  // 80 000 000 / 16 = 5 000 000 ticks per second
  // Wait 1 second
  timer1_write(5000000);
}

// void IRAM_ATTR onActivationButton() {
//   if(digitalRead(ACTIVATION_BUTTON_PIN) == HIGH) {
//     return;
//   }


//   Serial.println("Activation button pressed");
//   explosionTriggerTime = millis();
// }

// void IRAM_ATTR onModeButton() {
//   if(digitalRead(MODE_BUTTON_PIN) == HIGH) {
//     return;
//   }

  
// }


// Servo myServo;

void activateTimer1() {
  timer1_isr_init();
  timer1_attachInterrupt(onTimer);
  timer1_enable(TIM_DIV16, TIM_EDGE, TIM_SINGLE);
}

void setup() {
  pinMode(2, OUTPUT);
  digitalWrite(2, HIGH);

  Serial.begin(31250);

  pinMode(POWER_BUTTON_PIN, INPUT_PULLUP);
  pinMode(ACTIVATION_BUTTON_PIN, INPUT_PULLUP);
  //pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);
  delay(1000);

  if(digitalRead(POWER_BUTTON_PIN) == HIGH) {
    digitalWrite(2, LOW);
  }


  attachInterrupt(
    digitalPinToInterrupt(POWER_BUTTON_PIN),
    onPowerButton,
    CHANGE
  );
  
  // attachInterrupt(
  //   digitalPinToInterrupt(ACTIVATION_BUTTON_PIN),
  //   onActivationButton,
  //   CHANGE
  // );

  // attachInterrupt(
  //   digitalPinToInterrupt(MODE_BUTTON_PIN),
  //   onModeButton,
  //   CHANGE
  // );

  activateTimer1();
}

void loop() {
  delay(300);
  if(isTurnedOff && digitalRead(POWER_BUTTON_PIN) == HIGH) {
    digitalWrite(2, LOW);
  }

  // if(explosionTriggerTime != -1 && (millis() - explosionTriggerTime > 3000)) {
  //   explosionTriggerTime = -1;
  //   myServo.attach(4);
  //   myServo.write(0);
  //   delay(1000);
  //   myServo.write(170);
  //   delay(1000);
  //   myServo.detach();
  //   activateTimer1();
  // }
}


