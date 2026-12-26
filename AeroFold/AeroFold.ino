/*
  AeroFold - control program for the laundry folding robot
  ========================================================
  Runs on:  ESP32 DevKit (the "brain")
  Talks to: BTT SKR Pico running grblHAL (the "muscle" for the stepper motors)

  WHAT ONE CYCLE DOES (same order as the concept video)
    1. findGarment()     depth sensor finds the highest point of the laundry pile
    2. pickGarment()     claw drops, pinches the garment, lifts, checks it is held
    3. layGarment()      gantry drags it across the bed so it trails out flat
    4. smoothGarment()   closed claw tips wipe creases outward
    5. ironGarment()     AeroFold 2.0 only: heated plate passes over the fabric
    6. foldGarment()     bed panels fold: bin-side row, pile-side row, left, right
    7. bookFold()        claw folds the packet in half so it fits the bin
    8. binGarment()      claw lays the packet on the stack in the folded bin

  AXES (millimetres; same origin as the 3D fold-away model)
    X = along the X-beam, across the bed. 0 = left rail
    Y = along the rails.  0 = bin end, 970 = laundry pile end
    Z = height of the claw tips above the bed. 0 = touching the bed

  LIBRARY (Arduino Library Manager): "SparkFun VL53L5CX Arduino Library"
  Needs the "esp32" boards package, version 3.0 or newer.
*/

#include <Arduino.h>
#include <Wire.h>
#include <SparkFun_VL53L5CX_Library.h>

// ============================ 1. OPTIONS ====================================

#ifndef AEROFOLD_MODEL
#define AEROFOLD_MODEL 2      // 1 = AeroFold 1.0 (folds), 2 = AeroFold 2.0 (folds + irons)
#endif

#define PILE_AT_FAR_END 1     // as in the video: pile opposite the bin
#define PILE_IN_BIN     2     // as in the sketch: "unfolded laundry bin" compartment
#ifndef LAYOUT
#define LAYOUT PILE_AT_FAR_END
#endif

// ============================ 2. WIRING (ESP32 pins) ========================

const int PIN_GRBL_RX = 16;       // <- SKR Pico TX   (stepper controller)
const int PIN_GRBL_TX = 17;       // -> SKR Pico RX
const int PIN_SDA = 21;           // depth sensor on the folding head
const int PIN_SCL = 22;

const int PIN_SERVO_BIN_ROW  = 13;  // bed servo: row of panels nearest the bin
const int PIN_SERVO_PILE_ROW = 25;  // bed servo: row of panels nearest the pile
const int PIN_SERVO_LEFT     = 26;  // bed servo: left panel of the middle row
const int PIN_SERVO_RIGHT    = 27;  // bed servo: right panel of the middle row
const int PIN_SERVO_CLAW     = 33;  // folding head: opens/closes the two fingers
const int PIN_SERVO_IRON     = 32;  // folding head: swings the iron up/down

const int PIN_IRON_HEATER = 23;   // MOSFET switching the iron's PTC heater
const int PIN_IRON_TEMP   = 34;   // 100k thermistor on the iron, 4.7k pull-up to 3.3V
const int PIN_START       = 4;    // start button to GND
const int PIN_ESTOP       = 18;   // E-stop, normally-closed contact to GND
const int PIN_LED         = 2;    // status light

// ============================ 3. MACHINE GEOMETRY ===========================
// Measured from the 3D model. Re-measure on the real machine before first use.

// The bed stands on 25 mm supports, with the side-flap servos underneath.
// Z = 0 is the bed surface, so heights measured from the table subtract this.
const float BED_TOP = 31.5;       // table to bed surface: 25 mm supports + 6.5 mm panel

// Claw travel. The Y motors and X motor get in the way beyond these.
const float X_MIN = 70,  X_MAX = 520;
const float Y_MIN = 125, Y_MAX = 940;
const float Z_MIN = 0,   Z_MAX = 260;     // needs the 360 mm Z-column

const float Z_TRAVEL = Z_MAX;     // clears the bin walls and swinging panels
const float PARK_X = 330, PARK_Y = Y_MIN;   // over the bin, clear of every panel

// Bed: 3 rows x 3 columns of panels. These are the hinge (fold) lines.
const float BED_CENTER_X     = 330;
const float HINGE_BIN_ROW_Y  = 457;
const float HINGE_PILE_ROW_Y = 663;

// Bin for folded laundry (rear compartment)
const float FOLDED_X     = 170;
const float BIN_FLOOR_Z  = 50 - BED_TOP;   // the bin sits on the 50 mm base tray
const float BIN_WALL_Y   = 242;   // inside face of the wall next to the bed
const float PACKET_THICK = 25;    // one finished garment
const int   BIN_CAPACITY = 5;     // more would rise above the low wall by the bed

// Where to look for unfolded laundry, and how to drag it onto the bed
struct PickZone {
  float x0, x1, y;     // the claw searches along this line
  float floorZ;        // height of the surface under the pile
  float enterY;        // where the garment first comes down onto the bed
  float layEndY;       // where the claw lets go
};
#if LAYOUT == PILE_AT_FAR_END
// layEndY: the neck must stop near the edge of the bin-side row. When that row turns over,
// the neck then lands at the far edge of the packet, where binGarment() grips it.
// Not below 285: the folding head reaches 25 mm past the claw, and the bin wall is at 242.
const PickZone PICK = {100, 500, 915, 0, 850, 285};   // laundry tray floor level with the bed
#else
const PickZone PICK = {380, 510, 150, BIN_FLOOR_Z, 280, 780};
#endif

// Depth sensor position relative to the claw tips
const float TOF_DX = -13, TOF_DY = 16, TOF_DZ = 30;

// Speeds, mm/min
const float F_TRAVEL = 9000, F_DRAG = 5000, F_SMOOTH = 4000, F_IRON = 2400, F_Z = 3000;

// ============================ 4. TUNING =====================================

const int CLAW_OPEN = 70, CLAW_CLOSED = 8;     // claw servo degrees
const int IRON_UP = 0, IRON_DOWN = 90;         // iron servo degrees

const float PRESS_Z = 4;              // claw height when pressing the side creases

const float CLOTH_MIN_HEIGHT = 12;    // lower than this = no laundry left
const float GRAB_DEPTH = 15;          // how far the fingers sink into the pile
const int   GRAB_TRIES = 3;
const int   HOLD_NEAR_MM = 90;        // sensor zones closer than this see held cloth
const int   HOLD_EXTRA_ZONES = 8;     // this many more than an empty claw = holding

const float IRON_TARGET_C = 110;      // low setting, safe for most synthetics
const float IRON_MAX_C    = 150;      // above this = fault
const float IRON_FACE_BELOW_CLAW = 10;  // lowered iron must sit below the finger tips
const float IRON_DX = 70;               // iron centre is this far right of the claw,
const float IRON_DY = 20;               // and this far toward the pile
const float IRON_FRONT = 45;            // stowed iron sticks out this far toward the pile
const unsigned long IRON_MAX_ON_MS = 120000;  // heater on this long without reaching
                                              // target = bad thermistor or heater

// ============================ 5. HARDWARE OBJECTS ===========================

HardwareSerial &grbl = Serial2;       // link to the SKR Pico
SparkFun_VL53L5CX tof;                // 8x8 depth sensor on the folding head
VL53L5CX_ResultsData tofData;

struct Panel {                        // one motorised section of the folding bed
  const char *name;
  int pin;
  int flatDeg, foldedDeg;             // swap these if a servo is mounted mirrored
  int nowDeg;
};
Panel binRow    = {"bin-side row",  PIN_SERVO_BIN_ROW,  0, 172, 0};
Panel pileRow   = {"pile-side row", PIN_SERVO_PILE_ROW, 0, 172, 0};
// The side-flap servos sit under the bed. Each arm slides in a guide under its flap,
// so 124 servo degrees turn the flap itself about 135. The cloth drops the rest of the way.
// Never go above 127: the arm would get too close to the middle panel.
Panel leftFlap  = {"left flap",     PIN_SERVO_LEFT,     0, 124, 0};
Panel rightFlap = {"right flap",    PIN_SERVO_RIGHT,    0, 124, 0};
Panel *const PANELS[] = {&binRow, &pileRow, &leftFlap, &rightFlap};

// ============================ 6. STATE ======================================

bool  faulted = false;
bool  homed = false;
float posX = PARK_X, posY = PARK_Y, posZ = Z_MAX;   // last commanded claw position
int   ironDeg = IRON_UP;
bool  ironWanted = false, heaterOn = false;
unsigned long heaterOnSince = 0;
int   emptyClawZones = 0;       // sensor zones blocked by the bare fingers
int   garmentsInBin = 0;

// Leave the current function if a step fails, so nothing runs after a fault
#define TRY(step) do { if (!(step)) return false; } while (0)

// SERVO signal: 50 pulses a second, 500 us = 0 degrees, 2500 us = 180 degrees.
// 16-bit steps are about 0.03 degrees, so slow movements stay smooth.
void servoWrite(int pin, int degrees) {
  uint32_t pulseUs = 500 + degrees * 2000 / 180;
  ledcWrite(pin, pulseUs * 65536 / 20000);
}
void servoOn(int pin, int startDeg) {
  ledcAttach(pin, 50, 16);
  servoWrite(pin, startDeg);
}

// ============================ 7. SAFETY =====================================

void heater(bool on) {
  // IRON HEATER: MOSFET on/off
  if (on && !heaterOn) heaterOnSince = millis();
  heaterOn = on;
  digitalWrite(PIN_IRON_HEATER, on ? HIGH : LOW);
}

// Stop everything and stay stopped until the operator presses Start again.
bool fault(const char *why) {
  if (faulted) return false;
  faulted = true;
  homed = false;
  ironWanted = false;
  heater(false);                 // IRON HEATER off first
  grbl.write('!');               // GANTRY STEPPERS: feed hold (decelerate)
  delay(200);
  grbl.write(0x18);              // GANTRY STEPPERS: reset, drop queued moves
  servoWrite(PIN_SERVO_IRON, IRON_UP);      // IRON SERVO: get hot plate off the fabric
  ironDeg = IRON_UP;
  Serial.print("FAULT: ");
  Serial.println(why);
  return false;
}

float ironTemperature() {
  // IRON THERMISTOR: voltage divider -> resistance -> degrees C
  float mv = analogReadMilliVolts(PIN_IRON_TEMP);
  mv = constrain(mv, 1.0f, 3299.0f);
  float ohms = 4700.0f * mv / (3300.0f - mv);
  float kelvin = 1.0f / (1.0f / 298.15f + log(ohms / 100000.0f) / 3950.0f);
  return kelvin - 273.15f;
}

// Runs constantly, including during every wait and every move.
void tick() {
  // E-STOP: also cuts motor, servo and heater power in hardware. A broken wire
  // reads the same as a pressed button.
  if (digitalRead(PIN_ESTOP) == HIGH) fault("E-stop pressed");

#if AEROFOLD_MODEL == 2
  // IRON HEATER: simple thermostat with two cut-outs
  float c = ironTemperature();
  if (c > IRON_MAX_C) fault("iron too hot, or thermistor shorted");
  if (heaterOn && millis() - heaterOnSince > IRON_MAX_ON_MS)
    fault("iron not reaching temperature");
  if (!ironWanted || faulted)          heater(false);
  else if (c < IRON_TARGET_C - 3)      heater(true);
  else if (c > IRON_TARGET_C)          heater(false);
#endif
  delay(1);
}

bool waitFor(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) { tick(); if (faulted) return false; }
  return !faulted;
}

// ============================ 8. GANTRY (rails, X-beam, Z-column) ===========

// Send one line to the SKR Pico and wait for "ok".
bool gcode(const String &line, unsigned long timeoutMs = 5000) {
  if (faulted) return false;
  grbl.print(line);
  grbl.print('\n');
  String reply;
  unsigned long start = millis();
  while (millis() - start < timeoutMs) {
    tick();
    if (faulted) return false;
    while (grbl.available()) {
      char ch = grbl.read();
      if (ch == '\r') continue;
      if (ch != '\n') { reply += ch; continue; }
      if (reply == "ok") return true;
      if (reply.startsWith("error") || reply.startsWith("ALARM")) {
        Serial.println(line + " -> " + reply);
        return fault("stepper controller refused a move or hit a limit switch");
      }
      reply = "";                      // status text, ignore
    }
  }
  return fault("stepper controller not answering");
}

bool panelsAreFlat() {
  for (Panel *p : PANELS) if (p->nowDeg != p->flatDeg) return false;
  return true;
}

// Straight-line move of the claw tips; returns once the motors have stopped.
//   X -> X MOTOR on the X-beam (belt, moves the X-carriage)
//   Y -> both Y MOTORS on the rails (belts, move the whole X-beam)
//   Z -> Z MOTOR on the Z-column (lead screw, raises the folding head)
bool moveTo(float x, float y, float z, float feed) {
  if (!homed) return fault("move requested before homing");
  if (!panelsAreFlat()) return fault("gantry blocked: a bed panel is raised");
  if (x < X_MIN || x > X_MAX || y < Y_MIN || y > Y_MAX || z < Z_MIN || z > Z_MAX)
    return fault("move outside the machine");
  float dx = x - posX, dy = y - posY, dz = z - posZ;
  float dist = sqrt(dx * dx + dy * dy + dz * dz);
  if (dist < 0.05f) return true;
  // The lead screw is slower than the belts, so limit by its share of the move
  if (fabs(dz) > 0.05f) feed = min(feed, F_Z * dist / (float)fabs(dz));

  TRY(gcode("G1 X" + String(x, 1) + " Y" + String(y, 1) + " Z" + String(z, 1) +
            " F" + String(feed, 0)));
  posX = x; posY = y; posZ = z;
  // A tiny dwell only answers "ok" after all queued motion has finished
  return gcode("G4 P0.01", (unsigned long)(dist / feed * 60000.0f) + 10000);
}

bool moveZ(float z) { return moveTo(posX, posY, z, F_Z); }          // Z-COLUMN only

bool travelTo(float x, float y) {        // lift first, then cross over everything
  TRY(moveZ(Z_TRAVEL));
  return moveTo(x, y, Z_TRAVEL, F_TRAVEL);
}

bool park() { return travelTo(PARK_X, PARK_Y); }

// ============================ 9. SERVOS (bed panels, claw, iron) ============

bool sweep(int pin, int &nowDeg, int target, int msPerDeg) {
  while (nowDeg != target) {             // 1 degree at a time = smooth and gentle
    nowDeg += (target > nowDeg) ? 1 : -1;
    servoWrite(pin, nowDeg);
    TRY(waitFor(msPerDeg));
  }
  return true;
}

bool openClaw()  { servoWrite(PIN_SERVO_CLAW, CLAW_OPEN);   return waitFor(400); }  // CLAW SERVO
bool closeClaw() { servoWrite(PIN_SERVO_CLAW, CLAW_CLOSED); return waitFor(500); }  // CLAW SERVO

// BED PANEL SERVO: swing one panel over, pause, and return it flat.
bool foldPanel(Panel &p) {
  if (posY != PARK_Y || posZ != Z_TRAVEL) return fault("panel blocked: gantry not parked");
  if (!panelsAreFlat()) return fault("two panels would collide");
  Serial.print("  folding "); Serial.println(p.name);
  TRY(sweep(p.pin, p.nowDeg, p.foldedDeg, 12));   // lift and turn over (~2 s)
  TRY(waitFor(400));                                  // rows press; side flaps let the cloth drop
  return sweep(p.pin, p.nowDeg, p.flatDeg, 8);
}

// ============================ 10. DEPTH SENSOR (on the folding head) ========

bool readSensor() {
  unsigned long start = millis();
  if (tof.isDataReady()) tof.getRangingData(&tofData);   // throw away the old frame
  while (millis() - start < 1000) {
    if (tof.isDataReady() && tof.getRangingData(&tofData)) return true;
    TRY(waitFor(5));
  }
  return fault("depth sensor not answering");
}

bool zoneValid(int i) {
  return tofData.target_status[i] == 5 || tofData.target_status[i] == 9;
}

// Height of whatever is straight below the sensor (centre 4 of the 64 zones)
bool surfaceHeight(float &height) {
  TRY(readSensor());
  const int centre[4] = {27, 28, 35, 36};
  float nearest = 10000;
  for (int i : centre)
    if (zoneValid(i)) nearest = min(nearest, (float)tofData.distance_mm[i]);
  height = posZ + TOF_DZ - nearest;      // no echo -> very low -> treated as empty
  return true;
}

bool countNearZones(int &count) {
  TRY(readSensor());
  count = 0;
  for (int i = 0; i < 64; i++)
    if (zoneValid(i) && tofData.distance_mm[i] < HOLD_NEAR_MM) count++;
  return true;
}

// Cloth hanging from the fingers fills many extra zones at close range
bool checkHolding(bool &holding) {
  int near;
  TRY(countNearZones(near));
  holding = near >= emptyClawZones + HOLD_EXTRA_ZONES;
  return true;
}

// ============================ 11. START-UP ==================================

// Home all axes on their limit switches. Also clears a previous fault.
bool homeMachine() {
  faulted = false;
  tick();                                 // still E-stopped? then fault again
  if (faulted) return false;
  Serial.println("Homing");
  TRY(openClaw());                        // CLAW SERVO: let go of anything held
  TRY(sweep(PIN_SERVO_IRON, ironDeg, IRON_UP, 10));                  // IRON SERVO: stow
  for (Panel *p : PANELS) TRY(sweep(p->pin, p->nowDeg, p->flatDeg, 12));  // BED flat

  grbl.write(0x18);                       // SKR PICO: clean restart
  TRY(waitFor(1500));
  while (grbl.available()) grbl.read();

  TRY(gcode("$H", 90000));                // ALL STEPPERS: Z up first, then X and Y
  TRY(gcode("G21 G90 G94"));              // millimetres, absolute, mm/min
  // The switches sit at left / bin end / top, so tell the controller that
  TRY(gcode("G92 X" + String(X_MIN, 1) + " Y" + String(Y_MIN, 1) + " Z" + String(Z_MAX, 1)));
  posX = X_MIN; posY = Y_MIN; posZ = Z_MAX;
  homed = true;
  TRY(park());
  return countNearZones(emptyClawZones);  // DEPTH SENSOR: learn the empty claw
}

// ============================ 12. LAUNDRY STEPS =============================

// STEP 1. Scan the pile and return its highest point.
bool findGarment(float &x, float &z, bool &found) {
  found = false;
  z = PICK.floorZ + CLOTH_MIN_HEIGHT;
  for (float sx = PICK.x0; sx <= PICK.x1; sx += 40) {
    float clawX = constrain(sx - TOF_DX, X_MIN, X_MAX);  // X MOTOR: sensor over the spot
    float clawY = constrain(PICK.y - TOF_DY, Y_MIN, Y_MAX);
    TRY(travelTo(clawX, clawY));
    float h;
    TRY(surfaceHeight(h));                               // DEPTH SENSOR
    if (h > z) { z = h; x = clawX + TOF_DX; found = true; }
  }
  return true;
}

// STEP 2. Grab one garment. gotOne = false means the pile is empty.
bool pickGarment(bool &gotOne) {
  gotOne = false;
  for (int attempt = 0; attempt < GRAB_TRIES; attempt++) {
    float x = 0, top = 0;
    bool found;
    TRY(findGarment(x, top, found));
    if (!found) return true;

    TRY(openClaw());                                     // CLAW SERVO
    TRY(travelTo(constrain(x, X_MIN, X_MAX), PICK.y));   // X + Y MOTORS: above the spot
    float grabZ = max(top - GRAB_DEPTH - 8 * attempt, PICK.floorZ + 3);
    TRY(moveZ(grabZ));                                   // Z MOTOR: sink into the cloth
    TRY(closeClaw());                                    // CLAW SERVO: pinch
    TRY(moveZ(Z_TRAVEL));                                // Z MOTOR: lift
    TRY(checkHolding(gotOne));                           // DEPTH SENSOR: is it held?
    if (gotOne) return true;
    Serial.println("  missed, trying again deeper");
  }
  return fault("could not pick up a garment");
}

// STEP 3. Drag the garment over the bed; friction straightens it as it trails.
bool layGarment() {
  TRY(moveTo(BED_CENTER_X, PICK.enterY, Z_TRAVEL, F_TRAVEL));  // X + Y MOTORS
  TRY(moveZ(40));                                              // Z MOTOR: hem touches bed
  TRY(moveTo(BED_CENTER_X, PICK.layEndY, 40, F_DRAG));         // Y MOTORS: pull it out flat
  TRY(moveZ(4));
  TRY(openClaw());                                             // CLAW SERVO: release
  return moveZ(Z_TRAVEL);
}

// STEP 4. Wipe wrinkles from the middle outward with the silicone finger tips.
bool smoothGarment() {
  const float rows[] = {370, 500, 620, 740};
  TRY(closeClaw());                                            // CLAW SERVO: blunt tip
  for (float y : rows) {
    // Row 370 crosses the sleeves, so it goes wider than the body rows
    float reach = (y < 400) ? 185 : 165;
    for (int side = -1; side <= 1; side += 2) {
      TRY(moveTo(BED_CENTER_X, y, 30, F_TRAVEL));
      TRY(moveZ(2));                                           // Z MOTOR: light pressure
      TRY(moveTo(BED_CENTER_X + side * reach, y, 2, F_SMOOTH));// X MOTOR: wipe outward
      TRY(moveZ(30));
    }
  }
  return moveZ(Z_TRAVEL);
}

// STEP 5. AeroFold 2.0: iron in lanes along the garment.
bool ironGarment() {
#if AEROFOLD_MODEL == 2
  ironWanted = true;                                           // IRON HEATER: thermostat on
  while (ironTemperature() < IRON_TARGET_C - 5) TRY(waitFor(50));

  const float contactZ = IRON_FACE_BELOW_CLAW;   // claw height when the plate touches
  const float startY = 320 - IRON_DY, endY = 770 - IRON_DY;
  TRY(moveTo(200 - IRON_DX, startY, 60, F_TRAVEL));
  TRY(sweep(PIN_SERVO_IRON, ironDeg, IRON_DOWN, 10));               // IRON SERVO: swing down
  for (float laneX = 200; laneX <= 470; laneX += 65) {         // plate is 80 mm wide
    TRY(moveTo(laneX - IRON_DX, startY, 60, F_TRAVEL));
    TRY(moveZ(contactZ));                                      // Z MOTOR: plate on fabric
    TRY(moveTo(laneX - IRON_DX, endY, contactZ, F_IRON));       // Y MOTORS: never pause here
    TRY(moveZ(60));                                            // Z MOTOR: off the fabric
  }
  TRY(sweep(PIN_SERVO_IRON, ironDeg, IRON_UP, 10));                 // IRON SERVO: stow
  ironWanted = false;                                          // IRON HEATER: off
  heater(false);
  return moveZ(Z_TRAVEL);
#else
  return true;
#endif
}

// The side flaps stop at about 135 degrees, so the claw presses those two edges.
// It dabs straight down instead of wiping, so the loose layers are not dragged.
bool pressCreases() {
  const float edges[] = {BED_CENTER_X - 88, BED_CENTER_X + 88};   // 12 mm inside each crease
  TRY(closeClaw());                                               // CLAW SERVO: blunt tip
  TRY(travelTo(edges[0], HINGE_BIN_ROW_Y + 35));                  // X + Y MOTORS
  for (float x : edges) {
    for (float y = HINGE_BIN_ROW_Y + 35; y <= HINGE_PILE_ROW_Y - 30; y += 45) {
      TRY(moveTo(x, y, 40, F_TRAVEL));
      TRY(moveZ(PRESS_Z));                                        // Z MOTOR: press
      TRY(waitFor(200));
      TRY(moveZ(40));
    }
  }
  return moveZ(Z_TRAVEL);
}

// STEP 6. Fold with the bed. Order matches the video.
bool foldGarment() {
  TRY(park());                    // GANTRY: out of the way over the bin
  TRY(foldPanel(binRow));         // BED SERVO: collar end over the middle
  TRY(foldPanel(pileRow));        // BED SERVO: hem end over the middle
  // The video closes both sides at once, but each panel covers the whole middle
  // square, so they would hit each other. One at a time instead.
  TRY(foldPanel(leftFlap));       // BED SERVO: left side in
  TRY(foldPanel(rightFlap));      // BED SERVO: right side in
  return pressCreases();
}

// STEP 7. Fold the packet in half with the claw.
// The claw cannot travel closer than 125 mm to the bin end, so a full 206 mm
// packet cannot lie flat in the bin. A half packet (103 mm) can.
const float PACKET_MID_Y  = (HINGE_BIN_ROW_Y + HINGE_PILE_ROW_Y) / 2;
const float HALF_PACKET_L = HINGE_PILE_ROW_Y - PACKET_MID_Y;

bool bookFold() {
  TRY(openClaw());                                                      // CLAW SERVO
  TRY(travelTo(BED_CENTER_X, HINGE_BIN_ROW_Y + 15));                    // over creased edge
  TRY(moveZ(3));                                                        // Z MOTOR
  TRY(closeClaw());                                                     // CLAW SERVO: pinch
  TRY(moveTo(BED_CENTER_X, PACKET_MID_Y, 95, F_DRAG));                  // Y + Z: up ...
  TRY(moveTo(BED_CENTER_X, HINGE_PILE_ROW_Y - 15, 25, F_DRAG));         // ... and over
  TRY(openClaw());                                                      // CLAW SERVO
  return moveZ(Z_TRAVEL);
}

// STEP 8. Carry the packet to the bin and lay it on the stack.
// Grip the neck end, not the half-fold crease. Held by the crease, the collar and hem
// folds hang at the bottom and can drop open. At the neck end the claw pinches both
// halves together: the neck, the collar fold, the hem fold and the side flaps. The
// half fold hangs closed at the bottom.
// 28 mm in from the edge, because the neck lands about 20 mm short of it.
const float NECK_GRIP_Y = HINGE_PILE_ROW_Y - 28;

bool binGarment() {
  TRY(travelTo(BED_CENTER_X, NECK_GRIP_Y));                             // over the neck end
  TRY(moveZ(3));
  TRY(closeClaw());                                                     // CLAW SERVO: grip
  TRY(moveZ(Z_TRAVEL));
  bool holding;
  TRY(checkHolding(holding));                                           // DEPTH SENSOR
  if (!holding) return fault("folded garment slipped out of the claw");

  float stackTop = BIN_FLOOR_Z + garmentsInBin * PACKET_THICK;
  float startY = BIN_WALL_Y - 17;
  TRY(travelTo(FOLDED_X, startY));                                      // X + Y MOTORS
  TRY(moveZ(min(stackTop + HALF_PACKET_L + 5, Z_TRAVEL)));              // Z: half fold touches stack
  // Bring the stowed iron inside the bin wall before going any lower
  TRY(moveTo(FOLDED_X, BIN_WALL_Y - IRON_FRONT - 7, posZ, F_DRAG));     // Y MOTORS
  TRY(moveTo(FOLDED_X, startY - 95, stackTop + PACKET_THICK, F_DRAG));  // Y + Z: lay it down
  TRY(openClaw());                                                      // CLAW SERVO: release
  TRY(moveZ(Z_TRAVEL));
  TRY(checkHolding(holding));                                           // DEPTH SENSOR
  if (holding) return fault("garment stuck to the claw");
  garmentsInBin++;
  return true;
}

// Work through the whole pile. Returns false only after a fault.
bool runLoad() {
  garmentsInBin = 0;                      // operator empties the bin before Start
  if (!homed) TRY(homeMachine());
  while (garmentsInBin < BIN_CAPACITY) {
    Serial.print("Garment "); Serial.println(garmentsInBin + 1);
    bool gotOne;
    TRY(pickGarment(gotOne));
    if (!gotOne) break;
    TRY(layGarment());
    TRY(smoothGarment());
    TRY(ironGarment());
    TRY(foldGarment());
    TRY(bookFold());
    TRY(binGarment());
  }
  TRY(park());
  Serial.print(garmentsInBin >= BIN_CAPACITY ? "Bin full. Folded: " : "Pile empty. Folded: ");
  Serial.println(garmentsInBin);
  return true;
}

// ============================ 13. ARDUINO ENTRY POINTS ======================

void setup() {
  pinMode(PIN_IRON_HEATER, OUTPUT);
  digitalWrite(PIN_IRON_HEATER, LOW);     // IRON HEATER off before anything else
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_START, INPUT_PULLUP);
  pinMode(PIN_ESTOP, INPUT_PULLUP);

  Serial.begin(115200);                   // log to the computer
  grbl.begin(115200, SERIAL_8N1, PIN_GRBL_RX, PIN_GRBL_TX);   // SKR PICO

  for (Panel *p : PANELS) {               // BED SERVOS start flat
    p->nowDeg = p->flatDeg;
    servoOn(p->pin, p->flatDeg);
  }
  servoOn(PIN_SERVO_CLAW, CLAW_OPEN);     // CLAW SERVO starts open
  servoOn(PIN_SERVO_IRON, IRON_UP);       // IRON SERVO starts stowed

  Wire.begin(PIN_SDA, PIN_SCL);           // DEPTH SENSOR
  Wire.setClock(400000);
  if (!tof.begin()) fault("depth sensor not found");
  else if (!tof.setResolution(64) ||      // all 8x8 zones
           !tof.setRangingFrequency(10) || // 10 readings a second (the 8x8 limit is 15)
           !tof.startRanging()) fault("depth sensor setup failed");

  Serial.println("Ready. Press Start.");  // nothing moves until Start is pressed
}

void loop() {
  tick();
  // STATUS LIGHT: steady = ready, blinking = fault
  digitalWrite(PIN_LED, (!faulted || (millis() / 250) % 2) ? HIGH : LOW);

  if (digitalRead(PIN_START) == LOW) {
    while (digitalRead(PIN_START) == LOW) delay(10);   // wait for the button release
    runLoad();
  }
}
