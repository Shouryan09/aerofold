# AeroFold control code

Code for a laundry-folding machine: the full robot in `AeroFold/`, and a simpler tabletop folding board in `FoldingBoard/`. The code was written with Claude, an AI assistant. It passes its simulated tests but has not been proven on a finished machine.

`AeroFold/AeroFold.ino` is the program. Open it in the Arduino IDE, choose the "ESP32 Dev Module" board, and install the library **SparkFun VL53L5CX Arduino Library**. It needs the "esp32" boards package, version 3.0 or newer.

`simulator/run.sh` runs that same file against a simulated machine on a computer. It checks step order, travel limits, collisions and fault handling. It cannot tell you how real cloth behaves.

## Two controllers

| Board | Job |
|---|---|
| ESP32 | Runs the sketch: decisions, servos, depth sensor, iron, buttons |
| SKR Pico with grblHAL | Drives the X, Y (two motors) and Z steppers from the commands the ESP32 sends |

## SKR Pico starting settings

Confirm the setting numbers and the serial-port option against the documentation for your grblHAL build.

| Setting | Value | Assumes |
|---|---|---|
| `$100`, `$101` (X, Y steps/mm) | 80 | GT2 belt, 20-tooth pulley, 1.8° motor, 16 microsteps |
| `$102` (Z steps/mm) | 400 | 8 mm lead screw, 16 microsteps |
| `$110`, `$111` (X, Y max speed) | 9000 mm/min | |
| `$112` (Z max speed) | 3000 mm/min | |
| Homing | on; Z first and up, then X left and Y toward the bin | a switch on each axis |
| Hard limits | on | |
| Second Y motor | wired in series with the first, on the Y driver | no ganged-axis setting; the fourth driver stays spare |

## Wiring

Pin numbers are at the top of the sketch. Join the grounds of all boards. Servos need their own 5-6 V supply, not the ESP32's 5 V pin.

The E-stop must physically cut power to the motors, servos and iron. The code only notices that it was pressed. Fit a thermal fuse on the iron so it is safe even if the code stops running.

## Hardware changes needed before this can work

All of these are drawn in the "hardware update" copy of the 3D model, and the code uses the same heights. Parts and sizes are in `PARTS_LIST.md`.

1. **Lower the iron by about 4 cm.** In the original 3D model the lowered iron plate sits about 3 cm above the claw tips, so the claw hits the bed first. The code expects the plate 10 mm below the tips, 70 mm to the right of the claw and 20 mm toward the pile.
2. **Put the two side-flap servos under the flaps and raise the bed 2.5 cm.** In the original model they are at the edge of the pile-side row, which itself swings. No slim servo I found turns far enough, so standard servos go under the raised bed. Raise the laundry tray by the same amount. The bed surface is then 31.5 mm above the table (`BED_TOP`). See "Side-flap drive" below.
3. **Lower the bin wall next to the bed to 17 cm above the table or less.** The carried packet hangs to about 20 cm above the table; the original wall is 20 cm.
4. **Put the laundry pile inside the frame.** The claw reaches only 5-7 cm past the bed, so a pile on the floor beyond the legs is out of reach.
5. **Make the Z column 36 cm long, not 30.** At bed height a 30 cm column almost slides out of its carriage.
6. **Add three limit switches, a Start button and an iron thermistor.** The original model does not show them.

## Side-flap drive

Each servo pushes its flap up to about 135°. The cloth, now hanging face down, drops onto the middle, and the claw presses both creases. The arm's pin slides in a slotted guide under the flap, so the servo can also pull the flap back.

| Dimension | Size |
|---|---|
| Servo shaft | 30 mm outside the hinge pin and 20 mm below it, parallel to the hinge |
| Arm, shaft to pin | 70 mm long, at most 8 mm wide |
| Guide slot | 14 mm below the hinge pin line, running from 32 to 102 mm from the hinge |
| Slot in the flap for the arm | 14 mm wide, 35 mm in from the hinge edge |
| Servo turn | 0 to 124° (`leftFlap`, `rightFlap`) |

- **Never set the flap angle above 128.** Beyond that the arm gets too close to the middle panel.
- The servo body clears the flap by about 1.5 mm, so check the bracket height carefully.
- If a flap servo turns the wrong way, use `124, 0`, not `172, 0`.
- **Not proven:** whether the cloth lands neatly. Do the "Cloth test for the full robot" in `FoldingBoard/BUILD_GUIDE.md` before building the bed.

## First power-up

1. Take the servo horns off. Upload, then check each servo moves the expected way. Swap `flatDeg` and `foldedDeg` for any that are mirrored.
2. With the iron unplugged, press Start with one hand on the E-stop. Check that homing goes up, left, then toward the bin.
3. Measure the hinge positions, bed height (`BED_TOP`) and bin height, and correct section 3 of the sketch.
4. Run with no laundry, then one T-shirt, and only then connect the iron.
