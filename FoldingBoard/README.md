# AeroFold folding board

Lay a shirt on the board, hold both Start buttons for about 17 seconds, then take the folded shirt off the middle. Letting go of either button cuts the servo power, and so does a jammed panel. It uses the same servos, pins, bed and fold order as the full robot, so the parts carry over.

- **Program:** `FoldingBoard/FoldingBoard.ino`. No extra libraries needed, including for the current sensor. In the Arduino IDE, install the "esp32" boards package (3.0 or newer) and choose "ESP32 Dev Module".
- **Servo brackets, arms and guards:** the print files (`brackets/`) are not in this repository; see Stage 5 of `BUILD_GUIDE.md`.
- **Test on a computer:** `test/run.sh`. It checks order, speed, collisions, jams, sensor faults, the E-stop and the Start buttons. The currents in it are guesses, and it doesn't show how cloth behaves.
- **One shirt:** about 17 seconds.

## Parts: about $320

US dollars before shipping and tax, 24 December 2026. **~** marks my estimates; $110 of the total comes from listed prices. Most of it can be reused on the full robot, though the notched panels may not fit.

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Hinge servos | DS3225, 25 kg·cm, **180° version**, 40×20×40.5 mm. [4-pack](https://rcbuying.com/?p=46345) | 4 | $22.56 | $90.24 | Confirm the 180° version before ordering |
| Controller | ESP32-DevKitC-32E or another WROOM-32 board. [Octopart](https://octopart.com/part/espressif-systems/ESP32-DEVKITC-32E) | 1 | $10.00 | $10.00 |  |
| Servo power supply | 6 V, 5 A safety-certified plug-in adapter with short-circuit protection, and matching socket | 1 | ~$20.00 | $20.00 | One panel moves at a time; a stalled servo draws about 3 A |
| Controller power | USB phone charger and cable | 1 | ~$8.00 | $8.00 | Separate, so the ESP32 stays on when the E-stop cuts servo power |
| E-stop | Twist release, **2 normally-closed contacts**, rated at least 5 A at 6 V DC or higher | 1 | ~$20.00 | $20.00 | One contact cuts servo power, the other goes to pin 18. If yours is rated lower, add a relay |
| Start buttons | Momentary, normally open | 2 | ~$2.00 | $4.00 | Mounted at least 30 cm apart. Both must be held |
| Servo power relay | 5 V module, works from a 3.3 V signal, switches on with a high signal, contact rated 10 A at 30 V DC | 1 | ~$4.00 | $4.00 | Servos have power only during a fold |
| Current sensor | INA260 board, 15 A. [Adafruit 4226](https://www.adafruit.com/product/4226) | 1 | $9.95 | $9.95 | Cuts servo power when a panel jams. Solder its header and terminal block. Other sensor chips need different code |
| Resistors | 10 kΩ | 3 | | $1.00 | Pins 4, 19 and 23 |
| Box and cable clips | Closed flame-retardant project box, cable clamps, clips, heat-shrink | 1 | ~$11.00 | $11.00 | Keeps joints covered and leads away from moving panels |
| Fuse and capacitor | 5 A fuse with holder, and a 4700 µF 16 V capacitor across the servo supply | 1 | ~$5.00 | $5.00 | The capacitor stops voltage dips from upsetting the servos |
| Plywood | 6 mm birch, one 61×122 cm sheet | 1 | ~$25.00 | $25.00 | 2 rows, middle panel, 2 flaps, base and stiffeners |
| Surface finish | Varnish or smooth film | 1 | ~$5.00 | $5.00 | The ironing robot needs a heat-resistant surface instead |
| Hinges | Piano hinge, about 1 m, 27 mm (1-1/16 in) wide when open, 1 mm thick, with holes for #4 countersunk screws | 1 | ~$15.00 | $15.00 | A wider hinge puts its screws in the wrong place over the rails |
| Rails | 25×25 mm pine strip, 3 m | 1 | ~$10.00 | $10.00 | Hold the board 25 mm above the base and carry the row servos |
| Feet, brackets, screws | Four stick-on rubber feet, about 12 mm high, and all the screws listed in Stages 4 and 5 of `BUILD_GUIDE.md` | 1 | ~$35.00 | $35.00 | The hinge screws are small packs from a hardware store |
| Small supplies | Wood glue, self-adhesive felt strip (1 mm thick, 25 mm wide, 1.2 m), smooth thin packing tape, 120 and 220 grit sandpaper | 1 | ~$20.00 | $20.00 | You may already have most of these |
| Servo horns | Round 25T aluminium disc, 20 mm, four M3 holes on a 14 mm circle | 4 | ~$2.00 | $8.00 | Check whether your servos come with them |
| Printed parts | About 225 g PETG for the brackets, arms and guards in `brackets/`, plus test prints | 1 | ~$8.00 | $8.00 |  |
| Wiring | 18 AWG wire for servo power, thinner for signals, connectors | 1 | ~$8.00 | $8.00 |  |
| **Total** | | | | **$317.19** | |

## Building the board

Follow `BUILD_GUIDE.md`. In short: two one-piece rows and two flaps, all hinged to a fixed middle panel, with each servo's shaft directly in line with its hinge.

## Wiring

| From | To |
|---|---|
| 6 V supply + | 5 A fuse, then E-stop contact 1, then relay COM. Relay NO to sensor **Vin+**. Sensor **Vin−** to the red wire of all four servos |
| 6 V supply − | Servo brown or black wires, **and** ESP32 GND |
| ESP32 pins 13, 25, 26, 27 | Signal wires: collar row, hem row, left flap, right flap |
| ESP32 pin 18 | E-stop contact 2, then GND |
| ESP32 pin 4 | Left Start button, then GND. 10 kΩ from pin 4 to 3.3 V |
| ESP32 pin 19 | Right Start button, then GND. 10 kΩ from pin 19 to 3.3 V |
| ESP32 pin 23 | Relay input. 10 kΩ from pin 23 to GND |
| ESP32 5V and GND | Relay supply and GND |
| ESP32 3V3 and GND | Current sensor Vcc and GND |
| ESP32 pin 21 | Current sensor SDA |
| ESP32 pin 22 | Current sensor SCL |
| USB charger | ESP32 USB socket |

Do not power the servos from the ESP32. All four red servo wires must go through the sensor; one that goes round it has no jam protection.

## First run

See Stages 2 and 6 of `BUILD_GUIDE.md`. The jam limits in the program are starting guesses, so set your own in Stage 6 before folding a shirt. Always lay the panels flat by hand before you reset it. When power comes on, a servo jumps at full speed to its first position.
