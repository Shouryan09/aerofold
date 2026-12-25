/*
  AeroFold folding board
  ======================
  Lay a shirt on the board, hold both Start buttons, take the folded shirt off the middle.
  Letting go of either button cuts the servo power. So does a jammed panel: a sensor
  watches how much current the servos draw, which rises when something blocks them.

  Runs on an ESP32 DevKit. Uses the same servos, pins and fold order as the full
  AeroFold robot, so this hardware can be moved to the robot later.

                 collar row
          +--------+--------+--------+
          |        |        |        |
          +--------+--------+--------+
    left  |  flap  | MIDDLE |  flap  |  right     The middle panel never moves.
          +--------+--------+--------+
          |        |        |        |
          +--------+--------+--------+
                  hem row

  No extra libraries. Needs the "esp32" boards package, version 3.0 or newer.
*/

#include <Arduino.h>
#include <Wire.h>                     // for the current sensor. Comes with the boards package

// ============================ WIRING (ESP32 pins) ===========================

const int PIN_SERVO_COLLAR = 13;  // hinge servo: whole row at the collar end
const int PIN_SERVO_HEM    = 25;  // hinge servo: whole row at the hem end
const int PIN_SERVO_LEFT   = 26;  // hinge servo: left panel of the middle row
const int PIN_SERVO_RIGHT  = 27;  // hinge servo: right panel of the middle row
const int PIN_START_LEFT   = 4;   // LEFT START BUTTON to GND, 10k resistor to 3.3 V
const int PIN_START_RIGHT  = 19;  // RIGHT START BUTTON to GND, 10k resistor to 3.3 V
const int PIN_SERVO_POWER  = 23;  // SERVO POWER RELAY, HIGH = on, 10k resistor to GND
const int PIN_ESTOP        = 18;  // E-STOP, second normally-closed contact to GND
const int PIN_SENSOR_SDA   = 21;  // CURRENT SENSOR (INA260) SDA
const int PIN_SENSOR_SCL   = 22;  // CURRENT SENSOR (INA260) SCL
const int PIN_LED          = 2;   // STATUS LIGHT on the ESP32 board

// ============================ TUNING ========================================

const int LIFT_MS_PER_DEG   = 12;   // folding speed: 12 = about 2 s. Lower is faster
const int RETURN_MS_PER_DEG = 8;    // speed going back to flat
const int PRESS_MS          = 400;  // how long a panel presses the crease

const int SETTLE_MS         = 100;  // pause once flat, to notice a panel that didn't get there

const int START_DELAY_MS    = 1000; // pause between holding Start and the first movement
const int MAX_TRAVEL_DEG    = 172;  // beyond this a folded row hits the flap servos

// Jam limits, in milliamps (1000 mA = 1 A). The limits for each panel are in panels[] below.
const int REST_LIMIT_MA     = 500;  // most current allowed while all panels lie still
const int MIN_MOVING_MA     = 60;   // a moving servo always draws more than this
const int MAX_LIMIT_MA      = 1600; // panel limits above this are refused: too close to a stall

// ============================ HINGES ========================================

struct Panel {
  const char *name;
  int pin;
  int flatDeg, foldedDeg;           // swap these two if the servo is mirrored
  int nowDeg;
  int raiseMa;                      // jam limit while lifting the panel, up to vertical
  int lowerMa;                      // jam limit while lowering it, which takes less
};

// Folding stops at 172, not 180, to leave room for the thickness of the shirt.
// This is also the fold order: collar, hem, left, right.
// The last two numbers are STARTING GUESSES for the jam limits. Stage 6 of BUILD_GUIDE.md
// shows how to set them from the currents this program prints. Lower is gentler.
Panel panels[] = {
  {"collar row", PIN_SERVO_COLLAR, 0, 172, 0, 1300, 700},
  {"hem row",    PIN_SERVO_HEM,    0, 172, 0, 1300, 700},
  {"left flap",  PIN_SERVO_LEFT,   0, 172, 0, 700, 500},
  {"right flap", PIN_SERVO_RIGHT,  0, 172, 0, 700, 500},
};

// HINGE SERVO signal: 50 pulses a second, 500 us = 0 degrees, 2500 us = 180 degrees.
// 16-bit steps are about 0.03 degrees, so the panels move smoothly.
void servoOn(const Panel &p)  { ledcAttach(p.pin, 50, 16); }
void servoOff(const Panel &p) { ledcDetach(p.pin); }
void servoWrite(const Panel &p, int degrees) {
  uint32_t pulseUs = 500 + degrees * 2000 / 180;
  ledcWrite(p.pin, pulseUs * 65536 / 20000);
}

bool stopped = true;                // true after power-up or a stop, until the buttons are pressed
bool settingsOk = true;

// ============================ SAFETY ========================================

// E-STOP: its first contact cuts servo power directly. This is the second contact,
// so the code knows about it. A broken wire reads the same as a pressed button.
bool estopPressed() { return digitalRead(PIN_ESTOP) == HIGH; }

// START BUTTONS: both must be held, which keeps both hands away from the panels
bool bothHeld() {
  return digitalRead(PIN_START_LEFT) == LOW && digitalRead(PIN_START_RIGHT) == LOW;
}

// SERVO POWER RELAY: on only while a shirt is being folded
void servoPower(bool on) { digitalWrite(PIN_SERVO_POWER, on ? HIGH : LOW); }

// CURRENT SENSOR (INA260), between the relay and the servos, so it sees all four at once.
// Reads one 16-bit register. Returns false if the sensor doesn't answer.
const int SENSOR_ADDRESS = 0x40;
const int REG_CONFIG = 0x00, REG_CURRENT = 0x01, REG_VOLTAGE = 0x02, REG_MAKER = 0xFE;
const int SENSOR_CONFIG = 0x641F;        // average 16 readings: a fresh result every 12 ms

bool readSensor(int reg, int &value) {
  Wire.beginTransmission(SENSOR_ADDRESS);
  Wire.write((uint8_t)reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(SENSOR_ADDRESS, 2) != 2) return false;
  int high = Wire.read(), low = Wire.read();
  value = (int16_t)((high << 8) | low);
  return true;
}

// Before every fold, with the relay off: is the sensor there, and is the power really off?
// Returns the problem, or nullptr if all is well.
const char *sensorProblem() {
  int maker = 0, config = 0, volts = 0, amps = 0;
  Wire.beginTransmission(SENSOR_ADDRESS);
  Wire.write((uint8_t)REG_CONFIG);
  Wire.write((uint8_t)(SENSOR_CONFIG >> 8));
  Wire.write((uint8_t)(SENSOR_CONFIG & 0xFF));
  Wire.endTransmission();
  delay(30);                             // two fresh results
  if (!readSensor(REG_MAKER, maker) || maker != 0x5449 || !readSensor(REG_CONFIG, config)
      || config != SENSOR_CONFIG || !readSensor(REG_VOLTAGE, volts) || !readSensor(REG_CURRENT, amps))
    return "the current sensor isn't answering. Check its wiring";
  if (volts * 5 / 4 > 1000)              // one step is 1.25 mV
    return "the servos have power with the relay off. Unplug the 6 V supply and check the relay";
  if (abs(amps) * 5 / 4 > 50)            // one step is 1.25 mA
    return "the current sensor doesn't read zero with the power off";
  return nullptr;
}

int limitMa = 0;                         // jam limit in force now. 0 = not judging
int peakMa = 0;                          // highest steady current since the last watchCurrent()
int lastMa[3];                           // the newest three readings
const int NO_ANSWER = 32000;             // stands in for a reading the sensor failed to give

// Start judging the current against a new limit
void watchCurrent(int limit) {
  limitMa = limit;
  peakMa = lastMa[0] = lastMa[1] = lastMa[2] = 0;
}

// Every 15 ms: is the current too high? Three readings in a row must agree, and 15 ms is
// longer than the sensor takes to refresh, so they are three separate readings.
// One electrical spike or one lost message doesn't stop the fold.
bool jammed() {
  static unsigned long lastRead = 0;
  if (limitMa == 0 || millis() - lastRead < 15) return false;
  lastRead = millis();
  int raw = 0;
  lastMa[0] = lastMa[1];
  lastMa[1] = lastMa[2];
  lastMa[2] = readSensor(REG_CURRENT, raw) ? abs(raw) * 5 / 4 : NO_ANSWER;
  int steady = min(lastMa[0], min(lastMa[1], lastMa[2]));
  peakMa = max(peakMa, steady);
  return steady > limitMa;
}

void servosOff() {
  servoPower(false);                     // RELAY first: no power, no force
  for (Panel &p : panels) servoOff(p);   // ALL HINGE SERVOS: stop the signal
  limitMa = 0;                           // CURRENT SENSOR: nothing left to judge
}

void stopEverything(const char *why) {
  servosOff();
  if (stopped) return;
  stopped = true;
  Serial.print("STOPPED: "); Serial.println(why);
  Serial.println("Lay all panels flat by hand, then press both Start buttons once to reset.");
}

// Wait while watching the E-stop, both Start buttons and the current. Returns false if stopped.
bool waitFor(unsigned long ms) {
  static int releasedMs = 0;
  unsigned long start = millis();
  do {
    feedLoopWDT();                       // a frozen program restarts with the relay off
    if (estopPressed()) { stopEverything("E-stop"); return false; }
    releasedMs = bothHeld() ? 0 : releasedMs + 1;
    if (releasedMs > 20) {               // ignore contact bounce shorter than this
      releasedMs = 0;
      stopEverything("a Start button was let go");
      return false;
    }
    if (jammed()) {                      // CURRENT SENSOR: something is blocking a panel
      int limit = limitMa;
      stopEverything(peakMa == NO_ANSWER ? "the current sensor stopped answering"
                                         : "JAM. The servos drew too much current");
      if (peakMa != NO_ANSWER) {
        Serial.print("  mA drawn: "); Serial.print(peakMa);
        Serial.print(", limit: "); Serial.println(limit);
        Serial.println("  Unplug the 6 V supply, then clear whatever is blocking the panel.");
      }
      return false;
    }
    delay(1);
  } while (millis() - start < ms);
  return true;
}

// Refuse to run if the angles could drive a panel into the servos, or a jam limit is too high to work
bool settingsAreSafe() {
  for (Panel &p : panels) {
    int travel = abs(p.foldedDeg - p.flatDeg);
    if (travel > MAX_TRAVEL_DEG || min(p.flatDeg, p.foldedDeg) < 0 || max(p.flatDeg, p.foldedDeg) > 180) {
      Serial.print("Will not run: check the angles for "); Serial.println(p.name);
      return false;
    }
    if (min(p.raiseMa, p.lowerMa) <= 0 || max(p.raiseMa, p.lowerMa) > MAX_LIMIT_MA) {
      Serial.print("Will not run: check the jam limits for "); Serial.println(p.name);
      return false;
    }
  }
  return true;
}

// ============================ MOVEMENT ======================================

// HINGE SERVO: turn one degree at a time so the shirt is not thrown
bool turnTo(Panel &p, int target, int msPerDeg) {
  while (p.nowDeg != target) {
    p.nowDeg += (target > p.nowDeg) ? 1 : -1;
    servoWrite(p, p.nowDeg);
    if (!waitFor(msPerDeg)) return false;
  }
  return true;
}

// Swing one panel over the middle, press the crease, and lay it flat again.
// The next panel only starts once this one is flat, so two can never collide.
// Each way, the jam limit changes at vertical: lifting needs more current than lowering.
bool foldPanel(Panel &p) {
  Serial.print("Folding "); Serial.println(p.name);
  int upright = (p.flatDeg + p.foldedDeg) / 2;

  watchCurrent(p.raiseMa);               // lift off the board
  if (!turnTo(p, upright, LIFT_MS_PER_DEG)) return false;
  int raisePeak = peakMa;
  if (raisePeak < MIN_MOVING_MA) {       // CURRENT SENSOR: no current means no protection
    stopEverything("the sensor saw no current. Check that the servo's power goes through it");
    Serial.print("  mA drawn: "); Serial.println(raisePeak);
    return false;
  }
  watchCurrent(p.lowerMa);               // over onto the shirt, and press
  if (!turnTo(p, p.foldedDeg, LIFT_MS_PER_DEG) || !waitFor(PRESS_MS)) return false;
  int lowerPeak = peakMa;

  watchCurrent(p.raiseMa);               // lift off the shirt
  if (!turnTo(p, upright, RETURN_MS_PER_DEG)) return false;
  raisePeak = max(raisePeak, peakMa);
  watchCurrent(p.lowerMa);               // back down to flat
  if (!turnTo(p, p.flatDeg, RETURN_MS_PER_DEG) || !waitFor(SETTLE_MS)) return false;
  lowerPeak = max(lowerPeak, peakMa);

  Serial.print("  highest mA, raising: "); Serial.print(raisePeak);
  Serial.print(" (limit "); Serial.print(p.raiseMa);
  Serial.print("), lowering: "); Serial.print(lowerPeak);
  Serial.print(" (limit "); Serial.print(p.lowerMa); Serial.println(")");
  return true;
}

// ALL HINGE SERVOS: ask for flat first, then switch the power on
void powerUpFlat() {
  for (Panel &p : panels) {
    servoOn(p);
    p.nowDeg = p.flatDeg;
    servoWrite(p, p.flatDeg);
  }
  servoPower(true);                      // SERVO POWER RELAY
}

void foldShirt() {
  Serial.println("Keep holding both buttons.");
  if (!waitFor(START_DELAY_MS)) return;
  const char *problem = sensorProblem(); // CURRENT SENSOR: no working sensor, no fold
  if (problem) { stopEverything(problem); return; }
  powerUpFlat();
  if (!waitFor(150)) return;             // the current surges briefly as the servos wake up
  watchCurrent(REST_LIMIT_MA);
  if (!waitFor(200)) return;
  for (Panel &p : panels) if (!foldPanel(p)) return;
  servosOff();                           // nothing stays powered between shirts
  Serial.println("Done. Let go, then take the shirt from the middle panel.");
}

// ============================ ARDUINO ENTRY POINTS ==========================

void setup() {
  pinMode(PIN_SERVO_POWER, OUTPUT);     // SERVO POWER RELAY: off before anything else
  servoPower(false);
  Serial.begin(115200);
  pinMode(PIN_START_LEFT, INPUT_PULLUP);
  pinMode(PIN_START_RIGHT, INPUT_PULLUP);
  pinMode(PIN_ESTOP, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  Wire.begin(PIN_SENSOR_SDA, PIN_SENSOR_SCL, 400000);   // CURRENT SENSOR
  Wire.setTimeOut(5);                   // never wait long for a missing sensor
  settingsOk = settingsAreSafe();
  enableLoopWDT();
  Serial.println("Lay all panels flat, then press both Start buttons once to reset.");
}

void loop() {
  static bool armed = false;            // both buttons must be let go before each use
  static unsigned long firstDown = 0;   // when the first of the two was pressed

  if (estopPressed()) stopEverything("E-stop");

  // STATUS LIGHT: steady = ready, blinking = needs a reset
  digitalWrite(PIN_LED, (!stopped || (millis() / 250) % 2) ? HIGH : LOW);

  bool left  = digitalRead(PIN_START_LEFT) == LOW;
  bool right = digitalRead(PIN_START_RIGHT) == LOW;
  if (!left && !right) {
    armed = true;
    firstDown = millis();
  } else if (!(left && right)) {
    if (millis() - firstDown > 500) armed = false;   // press them together, so one can't be taped down
  } else if (armed) {
    armed = false;
    for (int i = 0; i < 50; i++) {      // ignore electrical noise and contact bounce
      if (!bothHeld() || estopPressed()) return;
      delay(1);
    }
    if (!settingsOk) {
      Serial.println("Will not run: fix the angles or jam limits in panels[].");
    } else if (stopped) {               // the first press only resets. Nothing moves
      stopped = false;
      Serial.println("Ready. Let go, lay a shirt face down, then hold both Start buttons.");
    } else {
      foldShirt();
    }
  }
  delay(1);
}
