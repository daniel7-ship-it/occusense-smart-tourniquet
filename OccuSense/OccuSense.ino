// ============================================================
//  OccuSense Automated Tourniquet Controller
//  Dependencies: Wire, LiquidCrystal_I2C, AceButton
// ============================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <AceButton.h>

using namespace ace_button;

// ============================================================
//  SENSOR, TARGET & TIMING DEFINITIONS
// ============================================================

const int FORCE_SENSOR_PIN = A0;

volatile int  targetADC              = 0;
volatile bool motorBusy              = false;
volatile bool emergencyStopTriggered = false;

unsigned long lastActivityTime       = 0;
const unsigned long INACTIVITY_LIMIT = 180000;  // 3 Minutes (180,000 ms)

volatile unsigned long releaseStartTime = 0;
const unsigned long RELEASE_DURATION    = 3000;  // 3-second reverse release
const unsigned long LONG_PRESS_DELAY    = 3000;  // Matches "HOLD BTN 3 SEC" (change to 5000 if 5s)

// ============================================================
//  LCD DEFINITIONS
// ============================================================

#define LCD_ADDR 0x27
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// ============================================================
//  PIN DEFINITIONS
// ============================================================

const int BTN_RED = 2;   // Hardware interrupt pin (INT0)
const int BTN_ORG = 3;
const int BTN_GRN = 4;

const int LED_RED = 11;
const int LED_ORG = 9;
const int LED_GRN = 10;

const int PWMA = 5;
const int AIN1 = 6;
const int AIN2 = 7;
const int STBY = 12;

// ============================================================
//  BUTTON OBJECTS
// ============================================================

AceButton    orgBtn(BTN_ORG);
AceButton    grnBtn(BTN_GRN);
ButtonConfig buttonConfig;

// ============================================================
//  LCD HELPER
// ============================================================

void printToLCD(const char* line1, const char* line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void showIdleReadyScreen() {
  printToLCD("SYSTEM READY", "HOLD BTN 3 SEC");
}

// ============================================================
//  MOTOR CONTROL
// ============================================================

void stopMotor() {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 0);
  motorBusy = false;
  targetADC = 0;
}

void startPressurizing(int targetADCValue, const char* goalLine) {
  digitalWrite(STBY, HIGH);
  targetADC = targetADCValue;
  motorBusy = true;

  // Forward drive toward target pressure
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 255);

  printToLCD("PRESSURIZING:", goalLine);
}

// ============================================================
//  INTERRUPT SERVICE ROUTINE  –  RED BUTTON (Pin 2)
// ============================================================

void redButtonISR() {
  lastActivityTime = millis();

  // Immediately reverse motor driver to depressurize
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  analogWrite(PWMA, 255);

  motorBusy              = true;
  targetADC              = -1;     // -1 indicates depressurizing / reverse mode
  releaseStartTime       = millis();
  emergencyStopTriggered = true;   // Handled safely in loop() for LCD update
}

// ============================================================
//  ACEBUTTON EVENT HANDLER  –  Green / Orange
// ============================================================

void handleEvent(AceButton* button, uint8_t eventType, uint8_t buttonState) {
  lastActivityTime = millis();

  if (eventType == AceButton::kEventLongPressed) {
    uint8_t pin = button->getPin();
    if (pin == BTN_GRN) {
      startPressurizing(500, "GOAL: 120mmHg");
    } else if (pin == BTN_ORG) {
      startPressurizing(1000, "GOAL: 170mmHg");
    }
  }
}

// ============================================================
//  WAKE SYSTEM
// ============================================================

void wakeSystem() {
  lcd.backlight();
  digitalWrite(LED_RED, HIGH);
  digitalWrite(LED_ORG, HIGH);
  digitalWrite(LED_GRN, HIGH);
  lastActivityTime = millis();
  showIdleReadyScreen();
}

// ============================================================
//  SETUP
// ============================================================

void setup() {
  Wire.begin();
  lcd.init();
  lcd.backlight();

  pinMode(BTN_RED, INPUT_PULLUP);
  pinMode(BTN_ORG, INPUT_PULLUP);
  pinMode(BTN_GRN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(BTN_RED), redButtonISR, FALLING);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_ORG, OUTPUT);
  pinMode(LED_GRN, OUTPUT);
  pinMode(PWMA,    OUTPUT);
  pinMode(AIN1,    OUTPUT);
  pinMode(AIN2,    OUTPUT);
  pinMode(STBY,    OUTPUT);

  buttonConfig.setEventHandler(handleEvent);
  buttonConfig.setFeature(ButtonConfig::kFeatureLongPress);
  buttonConfig.setLongPressDelay(LONG_PRESS_DELAY);
  grnBtn.setButtonConfig(&buttonConfig);
  orgBtn.setButtonConfig(&buttonConfig);

  wakeSystem();
}

// ============================================================
//  LOOP
// ============================================================

void loop() {
  grnBtn.check();
  orgBtn.check();

  // Immediately display emergency stop status when Pin 2 triggers
  if (emergencyStopTriggered) {
    emergencyStopTriggered = false;
    printToLCD("EMERGENCY STOP:", "DEPRESSURIZING");
  }

  int currentVal = analogRead(FORCE_SENSOR_PIN);

  // --- Active Motor State Machine ---
  if (motorBusy) {
    if (targetADC > 0) {
      // Pressurizing until target sensor reading is reached
      if (currentVal >= targetADC) {
        stopMotor();
        printToLCD("PRESSURE REACHED", "");
      }
    } else if (targetADC == -1) {
      // Depressurizing for fixed release window
      if (millis() - releaseStartTime >= RELEASE_DURATION) {
        stopMotor();
        printToLCD("RELEASED", "STAY SAFE");
      }
    }
  }

  // --- 3-Minute Inactivity Shutdown ---
  if (millis() - lastActivityTime > INACTIVITY_LIMIT) {
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_ORG, LOW);
    digitalWrite(LED_GRN, LOW);
    lcd.noBacklight();
    digitalWrite(STBY, LOW);
    stopMotor();
  }
}
