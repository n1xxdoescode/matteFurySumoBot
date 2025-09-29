// Sumo Bot 2.0
// code written by nixx (Marth Dacara from 10-Burgundy, San Jose National High School) in 09-13-25
#include <Wire.h>
#include <U8x8lib.h>
#include <NewPing.h>

// ----- Motor -----
namespace motor {
  // ----- Motor Pins -----
  constexpr uint8_t ENA = 10, IN1 = 34, IN2 = 36, IN3 = 38, IN4 = 40, ENB = 11;
  constexpr uint8_t PINS[6] = {ENA, IN1, IN2, IN3, IN4, ENB};

  // ----- Motor Movements -----
  constexpr uint8_t STOP[4] = {0, 0, 0, 0},
                    FWD[4] = {0, 1, 0, 1},
                    REV[4] = {1, 0, 1, 0},
                    CCW[4] = {1, 0, 0, 1},
                    CW[4] =  {0, 1, 1, 0};

  // ----- Motor Speed -----
  constexpr uint8_t BASE[2] = {127, 127},
                    SLOW[2] = {100, 100},
                    NORM[2] = {150, 150},
                    FAST[2] = {255, 255};

  // ----- Heavy Mode -----
  uint8_t HEVMODE = 0, HEV = 50;

  // ----- Motor Handling Functions -----
  void speed(const uint8_t (&SPEED)[2]) {
    // Speed
    for (int i = 0; i < 2; i++) {
      int pwm = SPEED[i];
      if (HEVMODE) pwm = (pwm > 255 - HEV) ? 255 : pwm + HEV;
      analogWrite((i == 0) ? ENA : ENB, pwm);
    }
  }
  void move(const uint8_t (&DIRECTION)[4]) {
    // Direction
    for (int p = 0; p < 4; p++) {
      digitalWrite(PINS[p+1], DIRECTION[p]);
    }
  }
}

// ----- Ultrasonic Sensor Pins -----
constexpr uint8_t TRIG = 4, ECHO = 5;

// ----- Peripheral Pins -----
constexpr uint8_t IRSENSOR = A3, 
                  BUTTON = 2;

// ----- Program Variables -----
bool onEdge = false, edging = false;

constexpr int targetDist = 30;
unsigned int enemyDist = 0;

// ----- Objects -----
U8X8_SSD1306_128X64_NONAME_SW_I2C display(21, 20, U8X8_PIN_NONE);
NewPing ultrasonic(TRIG, ECHO, targetDist);

// ----- Setup -----
void setup() {
  // Random Init
  randomSeed(analogRead(A0));

  // Serial Init
  Serial.begin(115200);

  // Motor Init
  for (int p = 0; p < 6; p++) {
    pinMode(motor::PINS[p], OUTPUT);
  }
  motor::move(motor::STOP); motor::speed(motor::BASE);

  // Display Init
  display.begin();
  display.setFont(u8x8_font_chroma48medium8_r);

  display.drawString(0, 0, "matteFury 2.0");

  display.drawString(0, 7, "SONAR:");
  displaySensor();

  // Ultrasonic Init
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);

  // Peripherals Init
  pinMode(IRSENSOR, INPUT);
  pinMode(BUTTON, INPUT_PULLUP);

  // Check if user wants heavy mode
  bool isReady = false;
  while (!isReady) {
    displayStatus("PRESS START");
    while (digitalRead(BUTTON)) {delay(10);}

    unsigned long pressStart = millis();
    delay(50);
    while (!digitalRead(BUTTON)) {delay(10);}

    unsigned long pressDuration = millis() - pressStart;
    if (pressDuration < 800) {
      isReady = true;
    } else if (pressDuration >= 800) {
      motor::HEVMODE = true;
      displayStatus("HEAVY MODE ON");
      delay(500);
    }
  }

  // Countdown
  display.drawString(0, 2, "STARTING IN");
  for (int s = 5; s >= 1; s--) {
    display.setCursor(12, 2);
    display.print(s);
    delay(990);
  }
}

// ----- Main Code -----
void loop() {
  // Look around for enemies
  if (lookForEnemies()) {
    // Attack
    motor::move(motor::STOP);
    motor::speed(motor::NORM); motor::move(motor::FWD);

    displayStatus("DETECTED!");

    for (int s = 0; s < 65536; s++) {
      // Update variables
      enemyDist = ultrasonic.ping_cm();
      delay(5);

      // If enemy goes away
      if (s > 50 && enemyDist == 0) {break;}

      // Display tasks
      if (s%10 == 0) {displaySensor();}
      if (s == 100) {displayStatus("ATTACKING...");}

      // Responsible for edges
      if (handleEdges()) {if (s < 150) {edging = true;}; break;}
      
      // Avoid hitting too hard
      if (enemyDist <= 6 && enemyDist != 0) {motor::speed(motor::FAST);}
      if (enemyDist >= 7) {motor::speed(motor::NORM);}
    }
  }
}

// ----- Rule Handling Functions -----
bool handleEdges() {
  // Check if on edge
  onEdge = false; // !digitalRead(IRSENSOR);

  if (onEdge) {
    // Back up
    motor::move(motor::STOP);
    motor::speed(motor::SLOW); motor::move(motor::REV);
    displayStatus("!!!EDGE!!!");
    Serial.println("!!!EDGE!!!");
    delay(790);

    // Redo the task
    motor::move(motor::STOP);
    return true;
  } else {
    // Don't do anything
    return false;
  }
}
bool lookForEnemies() {
  // Spin and scan
  motor::move(motor::STOP);
  motor::speed(motor::BASE); motor::move(motor::CCW);

  for (int s = 0; s < 200; s++) {
    // Update Variables
    enemyDist = ultrasonic.ping_cm();
    delay(5);

    // Redo when edges detected
    if (handleEdges()) {return false;}

    // STOP EDGING PLEASE
    if (edging) {
      if (s == 100) {edging = false;}
      if (s >= 100 && enemyDist <= targetDist && enemyDist >= 1) {return true;}
    } else {
      if (enemyDist <= targetDist && enemyDist >= 1) {return true;}
    }

    if (s == 3) {displayStatus("SCANNING...");}
  }

  // Redo when still no enemy
  return false;
}

// ----- Display Handling Functions -----
void displayStatus(String status) {
  // Clear status
  display.setCursor(0, 2);
  display.print("                ");

  // Print status
  display.setCursor(0, 2);
  display.print(status);
}
void displaySensor() {
  // Print ultrasonic distance 
  display.setCursor(7, 7);
  if (enemyDist <= 9) {
    display.print(String(enemyDist)+" ");
  } else {
    display.print(enemyDist);
  }
}
