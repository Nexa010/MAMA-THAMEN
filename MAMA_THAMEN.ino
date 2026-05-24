#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo steering;

#define CLK 2
#define DT 3
#define SW 4
#define SOS_BUTTON 5
#define BUZZER 8
#define GREEN_LED 9
#define RELAY 7
#define SERVO_PIN 6
#define SEAT1 A0
#define SEAT2 A1
#define SEAT3 A2

const int PASSWORD[] = {0, 1, 0, 1};
const int PASS_LENGTH = 4;

volatile int speed = 0;
int lastSpeed = -1;

unsigned long lastBuzzTime = 0;
unsigned long lastBlinkTime = 0;
unsigned long lastBrakeTime = 0;
unsigned long lastDebounceTime = 0;
unsigned long sosStartTime = 0;
unsigned long lastSOSDebounce = 0;
unsigned long sosAlertBuzzTime = 0;
unsigned long sosAlertBlinkTime = 0;
unsigned long sosPressStart = 0;

bool buzzState = false;
bool blinkState = false;
bool systemLocked = false;
bool braking = false;
bool sosActive = false;
bool sosSlowing = false;
bool sosAlertRunning = false;
bool sosAlertBuzzState = false;
bool sosAlertBlinkState = false;
bool overloaded = false;
bool relayClickedForOverload = false;
bool sosPressing = false;

int currentDigit = 0;
int enteredPassword[4] = {0, 0, 0, 0};
int digitPosition = 0;
bool enteringPassword = false;

bool lastButtonState = HIGH;
bool lastSOSState = HIGH;
bool buttonPressed = false;

void encoderISR() {
  static unsigned long lastInterruptTime = 0;
  unsigned long interruptTime = millis();
  if (interruptTime - lastInterruptTime > 5) {
    int dtState = digitalRead(DT);
    int clkState = digitalRead(CLK);
    if (!systemLocked && !braking && !sosActive &&
        !sosSlowing && !sosAlertRunning) {
      if (dtState != clkState) {
        if (overloaded) {
          speed = min(speed + 1, 30);
        } else {
          speed = min(speed + 1, 60);
        }
      } else {
        speed = max(speed - 1, 0);
      }
    } else if (enteringPassword) {
      if (dtState != clkState) {
        currentDigit = min(currentDigit + 1, 9);
      } else {
        currentDigit = max(currentDigit - 1, 0);
      }
    }
  }
  lastInterruptTime = millis();
}

void lockSystem() {
  systemLocked = true;
  enteringPassword = true;
  digitPosition = 0;
  currentDigit = 0;
  for (int i = 0; i < PASS_LENGTH; i++) enteredPassword[i] = 0;
  digitalWrite(RELAY, HIGH);
  // Steering stays centered when locked
  steering.write(45);
  noTone(BUZZER);
  digitalWrite(GREEN_LED, LOW);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("LOCKED! Password");
  lcd.setCursor(0, 1);
  lcd.print("Digit 1: 0      ");
}

void unlockSystem() {
  systemLocked = false;
  enteringPassword = false;
  braking = false;
  sosActive = false;
  sosSlowing = false;
  sosAlertRunning = false;
  speed = 0;
  lastSpeed = -1;
  digitPosition = 0;
  currentDigit = 0;
  relayClickedForOverload = false;

  // Relay clicks to signal unlock
  digitalWrite(RELAY, LOW);
  delay(100);
  digitalWrite(RELAY, HIGH);
  delay(100);
  digitalWrite(RELAY, LOW);

  // Steering oscillates left and right to show it is now free
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("UNLOCKED!       ");
  lcd.setCursor(0, 1);
  lcd.print("Steering free!  ");

  steering.write(0);   // left
  delay(400);
  steering.write(90);  // right
  delay(400);
  steering.write(0);   // left
  delay(400);
  steering.write(90);  // right
  delay(400);
  steering.write(45);  // back to center

  digitalWrite(GREEN_LED, HIGH);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Welcome back!   ");
  lcd.setCursor(0, 1);
  lcd.print("Drive safely!   ");
  delay(2000);
  lcd.clear();
}

void checkPassword() {
  bool correct = true;
  for (int i = 0; i < PASS_LENGTH; i++) {
    if (enteredPassword[i] != PASSWORD[i]) {
      correct = false;
      break;
    }
  }
  if (correct) {
    unlockSystem();
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Wrong Password!");
    lcd.setCursor(0, 1);
    lcd.print("Try again!      ");
    delay(2000);
    digitPosition = 0;
    currentDigit = 0;
    for (int i = 0; i < PASS_LENGTH; i++) enteredPassword[i] = 0;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("LOCKED! Password");
    lcd.setCursor(0, 1);
    lcd.print("Digit 1: 0      ");
  }
}

void setup() {
  pinMode(CLK, INPUT_PULLUP);
  pinMode(DT, INPUT_PULLUP);
  pinMode(SW, INPUT_PULLUP);
  pinMode(SOS_BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RELAY, OUTPUT);
  pinMode(SEAT1, INPUT);
  pinMode(SEAT2, INPUT);
  pinMode(SEAT3, INPUT);

  digitalWrite(RELAY, LOW);
  digitalWrite(GREEN_LED, HIGH);

  steering.attach(SERVO_PIN);
  steering.write(45); // start at center

  attachInterrupt(digitalPinToInterrupt(CLK), encoderISR, FALLING);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Mama Thamen");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(2000);
  lcd.clear();
}

void loop() {
  unsigned long now = millis();

  // Check overload
  int occupied = 0;
  if (digitalRead(SEAT1) == HIGH) occupied++;
  if (digitalRead(SEAT2) == HIGH) occupied++;
  if (digitalRead(SEAT3) == HIGH) occupied++;

  if (occupied >= 3) {
    overloaded = true;
    if (!relayClickedForOverload) {
      digitalWrite(RELAY, HIGH);
      delay(100);
      digitalWrite(RELAY, LOW);
      relayClickedForOverload = true;
    }
    if (speed > 30) speed = 30;
  } else {
    overloaded = false;
    relayClickedForOverload = false;
  }

  // SOS button — hold 500ms to trigger
  bool sosState = digitalRead(SOS_BUTTON);
  if (sosState == LOW && !sosPressing &&
      !systemLocked && !braking &&
      !sosSlowing && !sosAlertRunning) {
    sosPressing = true;
    sosPressStart = now;
  }
  if (sosState == HIGH) {
    sosPressing = false;
  }
  if (sosPressing && (now - sosPressStart >= 500)) {
    sosPressing = false;
    sosSlowing = true;
    lastBrakeTime = now;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SOS! EMERGENCY!");
    lcd.setCursor(0, 1);
    lcd.print("Slowing down... ");
  }

  // SOS stage 1 — slow down to 0
  if (sosSlowing) {
    if (now - lastBrakeTime >= 200) {
      if (speed > 0) {
        speed--;
        lastBrakeTime = now;
        tone(BUZZER, 1000);
        lcd.setCursor(0, 1);
        lcd.print("Speed: ");
        lcd.print(speed);
        lcd.print(" km/h  ");
      } else {
        sosSlowing = false;
        sosAlertRunning = true;
        sosStartTime = now;
        steering.write(45); // centered when locked
        digitalWrite(RELAY, HIGH);
        delay(100);
        digitalWrite(RELAY, LOW);
        noTone(BUZZER);
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("SOS! ALERT!     ");
        lcd.setCursor(0, 1);
        lcd.print("Seeking help... ");
      }
    }
    return;
  }

  // SOS stage 2 — alert for 20 seconds
  if (sosAlertRunning) {
    int remaining = 20 - (int)((now - sosStartTime) / 1000);

    // Tick tock buzzer
    if (now - sosAlertBuzzTime >= 150) {
      sosAlertBuzzState = !sosAlertBuzzState;
      if (sosAlertBuzzState) {
        tone(BUZZER, 2000, 80);
      } else {
        noTone(BUZZER);
      }
      sosAlertBuzzTime = now;
    }

    // Green LED blinks
    if (now - sosAlertBlinkTime >= 150) {
      sosAlertBlinkState = !sosAlertBlinkState;
      digitalWrite(GREEN_LED, sosAlertBlinkState);
      sosAlertBlinkTime = now;
    }

    // Update countdown every second
    if (now - lastBuzzTime >= 1000) {
      lcd.setCursor(0, 1);
      lcd.print("Time: ");
      lcd.print(remaining);
      lcd.print("s remaining  ");
      lastBuzzTime = now;
    }

    // After 20 seconds go to password lock
    if (remaining <= 0) {
      sosAlertRunning = false;
      noTone(BUZZER);
      digitalWrite(GREEN_LED, LOW);
      lockSystem();
    }
    return;
  }

  // Encoder button for password
  bool buttonState = digitalRead(SW);
  if (buttonState == LOW && lastButtonState == HIGH &&
      now - lastDebounceTime > 50) {
    buttonPressed = true;
    lastDebounceTime = now;
  }
  lastButtonState = buttonState;

  if (buttonPressed && enteringPassword) {
    buttonPressed = false;
    enteredPassword[digitPosition] = currentDigit;
    digitPosition++;
    if (digitPosition >= PASS_LENGTH) {
      checkPassword();
    } else {
      currentDigit = 0;
      lcd.setCursor(0, 0);
      lcd.print("LOCKED! Password");
      lcd.setCursor(0, 1);
      lcd.print("Digit ");
      lcd.print(digitPosition + 1);
      lcd.print(": 0      ");
    }
  }
  buttonPressed = false;

  if (enteringPassword) {
    lcd.setCursor(8, 1);
    lcd.print(currentDigit);
    lcd.print("  ");
    return;
  }

  // Braking sequence
  if (braking) {
    if (now - lastBrakeTime >= 300) {
      if (speed > 0) {
        speed--;
        lastBrakeTime = now;
      } else {
        lockSystem();
        braking = false;
      }
    }
    if (speed != lastSpeed) {
      lastSpeed = speed;
      lcd.setCursor(0, 0);
      lcd.print("BRAKING...      ");
      lcd.setCursor(0, 1);
      lcd.print("Speed: ");
      lcd.print(speed);
      lcd.print(" km/h  ");
    }
    tone(BUZZER, 1000);
    digitalWrite(GREEN_LED, LOW);
    return;
  }

  // Normal operation
  if (!systemLocked && !braking && !sosSlowing && !sosAlertRunning) {
    if (speed >= 50) {
      braking = true;
      lastBrakeTime = now;
      return;
    }

    // LED logic
    if (speed >= 40) {
      if (now - lastBlinkTime >= 300) {
        blinkState = !blinkState;
        digitalWrite(GREEN_LED, blinkState);
        lastBlinkTime = now;
      }
    } else {
      digitalWrite(GREEN_LED, HIGH);
    }

    // Buzzer logic
    if (speed >= 40) {
      if (now - lastBuzzTime >= 150) {
        buzzState = !buzzState;
        if (buzzState) {
          tone(BUZZER, 2500, 30);
        } else {
          noTone(BUZZER);
        }
        lastBuzzTime = now;
      }
    } else {
      noTone(BUZZER);
      buzzState = false;
    }

    // LCD update
    if (speed != lastSpeed) {
      lastSpeed = speed;

      lcd.setCursor(0, 0);
      lcd.print("Speed: ");
      lcd.print(speed);
      lcd.print(" km/h  ");

      lcd.setCursor(0, 1);
      if (overloaded && speed >= 30) {
        lcd.print("OVERLOAD! Capped");
      } else if (overloaded && speed < 30) {
        lcd.print("OVERLOAD! Max:30");
      } else if (speed < 40) {
        lcd.print("Status: SAFE    ");
      } else {
        lcd.print("WARNING! Slow!  ");
      }
    }
  }
}
