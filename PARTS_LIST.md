# AeroFold parts list

For one full-size prototype, matched to `AeroFold/AeroFold.ino`. Prices are US dollars before shipping and tax, from 24 December 2026.

A price with **~** is my estimate. The others came from shop listings and may have changed.

| | One prototype |
|---|--:|
| AeroFold 1.0 (folds) | **about $780** |
| AeroFold 2.0 (folds and irons) | **about $830** |

$381 of the $829 total is from listed prices; the rest is estimated.

## Changes to the design

Sizing the parts turned up five changes. The first four are now in the "hardware update" 3D model, and the code uses the new heights.

1. **Make the Z column 36 cm, not 30.** With the claw at bed height, only 3 mm of a 30 cm column is still held by its carriage. The machine becomes about 59 cm tall instead of 53. It still fits in the tray lengthwise.
2. **Raise the bed 2.5 cm.** I found no slim servo that turns 180°. The 10 mm thick KST X10 is strong enough but turns only about 100°, and the code needs 172°. Standard servos are 20 mm thick, so the two side-flap servos go under the raised bed and turn the flaps about 135°. The two row servos clip on beside it. "Side-flap drive" in `README.md` has the dimensions.
3. **Allow more packed space.** With the bed base and rails strapped on top, the packed robot is 9.5 cm thick instead of 7.
4. **Carry the power supply separately.** It measures 17.5 × 7.2 × 3.5 cm. It does not fit in the end pocket, which now holds the two row servos.
5. **Wire the two Y motors in series on the Y driver.** Users report that grblHAL's SKR Pico map pairs its spare driver with Z, not Y. Series wiring avoids editing the firmware. Reverse one coil on one motor if the two sides turn opposite ways.

Measure your finished bed height and correct `BED_TOP` in section 3 of the sketch if it is not 31.5 mm.

## Motors and motion

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| X and Y stepper motors | NEMA 17, 42×42×20 mm, 1 A. [StepperOnline 17HS08-1004S](https://www.omc-stepperonline.com/nema-17-bipolar-1-8deg-16ncm-22-6oz-in-1a-3-7v-42x42x20mm-4-wires.html) | 3 | $7.99 | $23.97 | 1 for X, 2 for Y |
| Z stepper motor | NEMA 17, 40 mm long, about 40 N·cm, 1-1.5 A | 1 | ~$13.00 | $13.00 | The model leaves room for 48 mm |
| Lead screw and nut | Tr8×8 (8 mm per turn), 350 mm, anti-backlash nut | 1 | ~$14.00 | $14.00 | Longer than in the model, see change 1 |
| Shaft coupler | 5 mm to 8 mm, flexible | 1 | ~$4.00 | $4.00 |  |
| Belt | GT2, 6 mm wide, 6 m | 1 | ~$10.00 | $10.00 | 2 Y loops and 1 X loop |
| Pulleys and idlers | GT2 20-tooth, 6 mm belt: 3 pulleys (5 mm bore) and 3 idlers | 1 | ~$15.00 | $15.00 | Set of 6 |
| V-wheels | Mini V-wheels with bearings and eccentric spacers | 16 | ~$1.80 | $28.80 | 4 per Y carriage, 4 for X, 4 for Z |
| Limit switches | Microswitch with lever, wired normally closed | 3 | ~$1.50 | $4.50 | X, Y, Z homing |

Subtotal: **$113**

## Servos

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Bed panel servos | DS3225, 25 kg·cm, **180° version**, 40×20×40.5 mm. [Example](https://aifitlab.com/products/dsservo-ds3225-sg-servo-motor) | 4 | $30.00 | $120.00 | Seen from $17 to $49 |
| Claw and iron servos | MG92B, 3.5 kg·cm at 6 V, 180° version. [Adafruit 2307](https://www.adafruit.com/products/2307) | 2 | $11.95 | $23.90 | Not the 360° version. Give the iron arm a hard stop so the servo doesn't take the pressing force |
| Flap arm pins | 4 mm steel pins with small nylon sleeves | 2 | ~$2.00 | $4.00 | They slide in the printed guides under the side flaps |

Subtotal: **$148**

## Boards and sensors

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Main controller | ESP32-DevKitC-**32E** or another WROOM-32 board. [Octopart](https://octopart.com/part/espressif-systems/ESP32-DEVKITC-32E) | 1 | $10.00 | $10.00 | Avoid WROVER boards: their memory uses pins 16 and 17, which the code needs |
| Stepper controller | BIGTREETECH SKR Pico V1.0, 4 TMC2209 drivers built in. [Details](https://global.bttwiki.com/SKR%20Pico.html) | 1 | $36.00 | $36.00 | $36 is a 2022 price; one current listing is $65 |
| Depth sensor | SparkFun VL53L5CX. [SEN-18642](https://www.sparkfun.com/sparkfun-qwiic-tof-imager-vl53l5cx.html) | 1 | $32.50 | $32.50 | May be on back-order. The Mini, SEN-19013, is $25.95 |
| Sensor cable extenders | SparkFun QwiicBus EndPoint (PCA9615). [COM-16988](https://www.sparkfun.com/sparkfun-qwiicbus-endpoint.html) | 2 | $14.95 | $29.90 | Plain I2C is unreliable over the 1-2 m of moving cable to the head |
| Sensor cables | Flexible Ethernet cable 2 m, and 2 Qwiic cables | 1 | ~$9.00 | $9.00 |  |
| Start button | Momentary, normally open, panel mount | 1 | ~$2.00 | $2.00 |  |

Subtotal: **$119**

## Power and safety

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Power supply | 24 V, 6.67 A, 160 W. [Mean Well GST160A24-R7B](https://www.digikey.co.uk/en/products/detail/mean-well-usa-inc/GST160A24-R7B/7703602) | 1 | $60.00 | $60.00 | Mains cord sold separately |
| Mains cord and DC socket | C13 cord, and a panel socket matching the R7B's 4-pin DIN plug | 1 | ~$12.00 | $12.00 |  |
| Servo supply | 24 V to 6 V, 5.5 A. [Pololu D36V50F6](https://www.pololu.com/product/4092) | 1 | $44.95 | $44.95 | Generic 10 A converters cost about $12 |
| Logic supply | 24 V to 5 V, 1 A or more | 1 | ~$10.00 | $10.00 | Feeds the ESP32. Wire it **before** the safety relay, so the ESP32 stays on to report the E-stop |
| E-stop button | 22 mm, twist release, **2 normally-closed contacts** | 1 | ~$20.00 | $20.00 | One contact drives the relay, the other goes to ESP32 pin 18 |
| Safety relay | 24 V coil, normally-open contact rated 10 A at 24 V DC, with socket and diode | 1 | ~$12.00 | $12.00 | Needed because the E-stop contacts I found are rated only 2-3 A DC; the machine can draw 5.4 A |
| Fuses | 10 A main and 5 A heater, with holders | 1 | ~$6.00 | $6.00 |  |

Subtotal: **$165**

## Iron (AeroFold 2.0 only)

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Heater | 24 V PTC, 80 W, 75×35 mm. [RS PRO 336742](https://uk.rs-online.com/web/p/heating-elements/0336742) | 1 | ~$12.00 | $12.00 | Listed at £8.63 for two in the UK. Listings disagree on peak temperature (100 °C or 220 °C). **Confirm it is above 150 °C before buying** |
| Iron plate | Aluminium, 80×50×**3 mm**, polished, rounded edges | 1 | ~$6.00 | $6.00 | A 6 mm plate heats too slowly and trips the code's 2-minute cutoff |
| Thermistor | 100k NTC, B3950, rated to 200 °C or more, plus a 4.7k resistor | 1 | ~$3.00 | $3.00 |  |
| Thermal fuse | One-shot, about 167 °C, in series with the heater | 1 | ~$2.00 | $2.00 | Clamp it to the plate. Crimp it, because soldering can blow it |
| Heater switch | MOSFET module, 3.3 V logic input, 10 A or more | 1 | ~$5.00 | $5.00 |  |
| Heat-resistant parts | Silicone wire, PTFE spacers, high-temperature tape | 1 | ~$10.00 | $10.00 | Printed plastic must not touch the plate |

Subtotal: **$38**

## Frame and bed

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Aluminium extrusion | 2020 V-slot, 1 m bars | 5 | ~$10.00 | $50.00 | Cut list below |
| Hinges and corner hardware | 4 leg hinges, 2 rail hinges with cam levers, brackets, T-nuts, M3-M5 screws | 1 | ~$45.00 | $45.00 |  |
| Plywood | 6 mm birch, one 61×122 cm sheet | 1 | ~$25.00 | $25.00 | 9 bed panels and the base tray |
| Bed base | 54×20.3 cm plywood, 3-4 mm, with four 21 mm posts | 1 | ~$10.00 | $10.00 | Carries the middle panel and the two side-flap servos |
| Bed rails | 25 mm tall × 19 mm wide, 62 cm long | 2 | ~$4.00 | $8.00 | Hold the bed 2.5 cm off the table |
| Bed surface | Smooth heat-resistant sheet, 60×62 cm | 1 | ~$15.00 | $15.00 | Must survive the 110 °C iron |
| Bed hinges | Piano hinge, about 2.5 m | 1 | ~$15.00 | $15.00 |  |
| Fabric and poles | Bin walls, divider, laundry tray, 4 poles | 1 | ~$15.00 | $15.00 |  |
| Printed parts | About 1 kg PETG filament | 1 | ~$22.00 | $22.00 | Carriages, motor mounts, tool head, servo brackets, flap arms and guides |
| Claw tips | Silicone pads | 1 | ~$5.00 | $5.00 |  |
| Wiring | Wire, connectors, cable chain, heat-shrink | 1 | ~$35.00 | $35.00 |  |

Subtotal: **$245**

## Extrusion cut list

| Bar | Cuts |
|---|---|
| 1 and 2 | 48.2 cm + 48.8 cm (one folding rail each) |
| 3 and 4 | 34.5 cm + 34.5 cm (two legs each) |
| 5 | 60 cm (X-beam) + 36 cm (Z column) |

## Why these sizes

These are calculations, not tests.

| Load | Needed | Chosen | Margin |
|---|--:|--:|--:|
| Folding a bed row (0.55 kg plywood + garment) | 8.3 kg·cm | about 22 kg·cm at 6 V | 2.6× |
| Folding a side flap, through its sliding arm | 4 kg·cm | about 22 kg·cm at 6 V | 5× |
| Lifting the head (1.3 kg) | 3 N·cm | about 40 N·cm | large |
| Peak power | 130 W | 160 W | 1.2× |

## Buy these first

Test the riskiest parts before paying for the rest: the ESP32, one MG92B servo for the claw, the depth sensor and a 6 V supply. If the claw cannot lift a folded shirt without opening it, the head needs redesigning, and the frame may change with it.
