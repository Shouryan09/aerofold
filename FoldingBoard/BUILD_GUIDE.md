# Folding board: build and test guide

Work through the stages in order. Each ends with a check; don't move on until it passes. Parts are listed in `README.md`.

The dimensions come from calculations, not a finished build. Stages 1 and 2 are there to catch mistakes before you cut wood.

**Tools:** saw, drill, screwdrivers, soldering iron, multimeter, ruler, protractor, calipers, hex keys (one short), and a 3D printer.


## Safety

- **Hold both Start buttons for the whole fold.** They are meant to keep both your hands away from the panels. Letting go of either one cuts the servo power. Never tape a button down or move them closer together.
- Keep everyone else, especially children, away while it is folding. The buttons only protect the person holding them. A current sensor is meant to cut the power when something blocks a panel, but **don't rely on it to protect fingers**. It only reacts after the panel is already pressing, and close to a hinge that can still be over 100 N (about 10 kg). The guards make the openings around the flap servos smaller, but they don't stop a panel closing on a hand.
- Letting go, pressing the E-stop or a jam cuts servo power, so **a raised panel drops**, or rests on whatever blocked it. Lift it off by hand.
- Unplug the 6 V supply before touching the wiring, a servo or an arm, and whenever you finish using the board. Never leave it plugged in unattended.
- Use a safety-certified 6 V adapter and USB charger with built-in short-circuit protection.
- Never power the servos from the ESP32.

## How it goes together

Seen from above, standing at the hem end:

```
   [collar servo]=+--------------------------+
                  |        collar row        |   one piece, 599 x 206
                  +--------+--------+--------+
                  |  left [S]       [S] right|   [S] = flap servo, sitting
                  |  flap  | MIDDLE |  flap  |         on the hinge line
                  +--------+--------+--------+
                  |         hem row          |   one piece, 599 x 206
                  +--------------------------+=[hem servo]
```

- All four servos drive their hinge **directly**, with the shaft in line with the hinge pin.
- The rows are hinged **to the middle panel only**. If they were also hinged to the flaps, the flaps couldn't move.
- Point the shafts like this, so all four servos turn the same way:

| Servo | Where | Shaft points toward |
|---|---|---|
| Collar row | Left end of the row | The right |
| Hem row | Right end of the row | The left |
| Left flap | Middle of the left hinge line | The collar |
| Right flap | Middle of the right hinge line | The hem |

## Stage 1: Cardboard mock-up

Do this before buying plywood.

1. Cut two 599 × 206 mm rows, one 199 × 206 mm middle panel and two 199 × 202 mm flaps from stiff cardboard.
2. Tape them together on the top face. Tape the rows to the middle panel only.
3. Lay a T-shirt face down with its collar toward the collar row. Fold in the sleeves and anything that hangs over the edge.
4. By hand, fold and flatten each part in order: collar row, hem row, left flap, right flap.

**Check:** the shirt ends up as a neat packet on the middle panel. If your shirts are too big, change the panel sizes now.

## Cloth test for the full robot (135° flaps)

This is not needed for the folding board, whose flaps turn 172°. The full robot's side flaps stop at about 135° and let the cloth drop the rest of the way. This test shows whether that works before you build the robot's bed.

**You need:** the Stage 1 mock-up, smooth packing tape, spare cardboard, a ruler, a phone to film with, and one thin and one thick T-shirt.

### Set up

1. Cover the top faces with smooth packing tape. Bare cardboard grips cloth more than the varnished bed will.
2. In the middle of each flap's hinge edge, cut a slot 14 mm wide and 35 mm deep. The robot's flaps need it for the servo arm.
3. Make an angle gauge: a cardboard right-angled triangle with two equal 150 mm sides. Its other two corners are 45°.
4. Before each flap fold, stand the gauge on the empty collar row, close to the flap. Put one 45° corner on the flap's hinge line, with a 150 mm side flat on the row and pointing toward the opposite flap.

When the flap lines up with the gauge's sloping edge, it has turned 135°. It leans over the middle panel, 45° short of lying flat.

### Do one run

1. Lay the shirt face down, fold in anything that hangs over the edge, and smooth it.
2. Fold the collar row right over, press, and lay it flat again. Do the same with the hem row.
3. Tip the **left flap** up to the gauge in about 1½ seconds. Hold for half a second, then lower it in about 1 second. Don't touch the cloth or shake the flap.
4. Move the gauge to the right hinge line and do the same with the **right flap**.
5. Measure and write down the result **before** pressing anything.
6. With one fingertip, press straight down at four evenly spaced places along each side crease, about 12 mm in from the edge. Don't wipe. This copies what the claw does.

**A run passes if:**

- both sides land on the middle panel and stay there when the flap goes back
- nothing is bunched up or caught in a slot
- after pressing, the packet is no more than 220 mm wide and lies flat

### Record the results

First do three runs with each shirt, turning the flaps **fully over** by hand. If those fail too, the problem is the mock-up or how the shirt is laid, not the 135° angle. Fix that first.

Then do ten runs at 135° with each shirt. Film a few from the side.

**Thin shirt**

| Run | Left side landed? | Right side landed? | Width after pressing (mm) | Pass? | What went wrong |
|--:|---|---|--:|---|---|
| 1 | | | | | |
| 2 | | | | | |
| 3 | | | | | |
| 4 | | | | | |
| 5 | | | | | |
| 6 | | | | | |
| 7 | | | | | |
| 8 | | | | | |
| 9 | | | | | |
| 10 | | | | | |

**Thick shirt**

| Run | Left side landed? | Right side landed? | Width after pressing (mm) | Pass? | What went wrong |
|--:|---|---|--:|---|---|
| 1 | | | | | |
| 2 | | | | | |
| 3 | | | | | |
| 4 | | | | | |
| 5 | | | | | |
| 6 | | | | | |
| 7 | | | | | |
| 8 | | | | | |
| 9 | | | | | |
| 10 | | | | | |

### What the result means

These pass marks are suggestions, not measured limits.

| Passes out of 10, for the worse shirt | What to do |
|---|---|
| 9 or 10 | The idea holds up. Go ahead with the robot's flap design |
| 6 to 8 | Try the fixes below, then do ten more runs |
| 5 or fewer | Don't build the 135° flaps. Look at the two full-length flaps instead |

| Problem | Try |
|---|---|
| Cloth slides back as the flap lowers | Hold for 1 second instead of half, and lower more slowly |
| Cloth sticks to the flap | A smoother surface |
| Cloth lands short or bunched | Tip the flap a little faster |
| Cloth catches in the slot | Round the slot's edges, or make it narrower. The arm is up to 8 mm wide |
| Side springs open after pressing | Press for longer, or at more places |

Don't fix a failure by tipping past 135°. The robot's arm has very little room beyond that.

**What this can't show:** you laid the shirt by hand, but on the robot the claw drags it onto the bed. A pass here proves the flap idea, not the whole machine.

## Stage 2: Electronics on the bench

Use no wood and **no servo arms**.

### Load the program

1. In the Arduino IDE, install the **esp32** boards package (3.0 or newer).
2. Open `FoldingBoard/FoldingBoard.ino`, choose **ESP32 Dev Module**, plug in the ESP32 by USB and upload.
3. Wire the two Start buttons: left between pin 4 and GND, right between pin 19 and GND. Add a 10 kΩ resistor from each pin to 3.3 V.
4. Fit a temporary wire from pin 18 to GND. It stands in for the E-stop.
5. Solder the header and terminal block onto the current sensor. Wire its Vcc to the ESP32's **3V3** pin (not 5V), GND to GND, SDA to pin 21 and SCL to pin 22. Keep these wires under about 20 cm. Leave Vin+ and Vin− empty for now.
6. Open the Serial Monitor at **115200** and press the ESP32's reset (EN) button.

**Check:** it asks you to lay the panels flat, and the blue light, if your board has one on pin 2, blinks.

7. Press both buttons together and let go. It prints `Ready`, and the light stays on.
8. Hold both. After about a second it prints `Folding collar row`, then about a second later `STOPPED: the sensor saw no current`. That's right for now: with no servos connected there is no current, and it won't run without jam protection.
9. Reset it and hold both again, but let one go as soon as you see `Folding collar row`. It prints `STOPPED: a Start button was let go`.
10. Reset it, start again, and pull out the pin 18 wire at the same point. It prints `STOPPED: E-stop`. Put the wire back.
11. Unplug the USB, pull out the sensor's SDA wire, plug in again, reset and hold both. It prints `STOPPED: the current sensor isn't answering`, and never names a panel. Unplug, and refit the wire.

### Wire the power

With everything unplugged:

1. Connect the relay module: input to pin 23, supply to the ESP32's 5V pin, and GND to GND. Set it to switch on with a **high** signal. Add a 10 kΩ resistor from pin 23 to GND, so it stays off while the ESP32 starts.
2. Wire the 6 V supply + to the 5 A fuse, then E-stop contact 1, then the relay's **COM** terminal. Wire the relay's **NO** terminal to the sensor's **Vin+**, and the sensor's **Vin−** to all four red servo wires. Don't use NC, and don't let any red wire go round the sensor.
3. Wire the 6 V supply − to the brown or black servo wires **and** to ESP32 GND.
4. Connect the capacitor between the fuse's output and supply −, before the E-stop. Its striped leg goes to −. A reversed capacitor can burst.
5. Replace the temporary pin 18 wire with E-stop contact 2, going to GND.

Use 18 AWG wire for all servo power, and cover every joint with heat-shrink. Before connecting any servo, plug everything in and measure at the servo connector. Set the meter to a fixed 20 V range: with no servo connected, the power is only on for just over a second before the sensor check stops it. Reset and repeat if you miss it.

**Check:**

| State | Servo connector |
|---|---|
| Plugged in, no buttons held | 0 V |
| Both Start buttons held, after the 1-second pause | About 6 V, right polarity |
| One button let go | 0 V |
| Both held, then E-stop pressed | 0 V |
| USB unplugged | 0 V |

Don't connect a servo until all five are right.

### Test each servo

1. Unplug the 6 V supply. Connect one servo, with its signal wire on pin 13. Stick a paper pointer on its shaft.
2. Do the **safe start** below. The servo may jump when its power first comes on.
3. Watch the pointer during `Folding collar row`. Note the angle and the direction, looking straight at the end of the shaft.
4. After the collar row it stops with `the sensor saw no current`, because the hem servo isn't connected. That's expected.
5. Repeat for the other three servos, one at a time on pin 13.

**Check:** each turns about **172°**.

- **About 260°:** you have the 270° version. Exchange it.
- **Well under 170°:** it can't fold a panel fully. Exchange it.
- **Direction:** a panel folds when its shaft turns **anticlockwise**. If yours go clockwise, change `0, 172` to `172, 0` on all four `panels[]` lines and upload again.

Then connect all four to pins 13 (collar), 25 (hem), 26 (left) and 27 (right) and run a full cycle.

**Check:** they move one at a time in that order, it prints `Done`, and the ESP32 never restarts. After each panel it prints the highest current it saw. If it stops with `saw no current` although the servo moved, check that the red wire goes through the sensor. If the servo did move and the wiring is right, lower `MIN_MOVING_MA` to about half the `mA drawn` it printed. If that number is close to 0, the current isn't going through the sensor.

### Safe start: use this every time

1. Press the E-stop in.
2. Plug in the USB charger, then the 6 V supply. The light blinks.
3. Lay every panel flat by hand.
4. Release the E-stop.
5. Press both Start buttons together and let go. The light stays on. Nothing should move.
6. Check that everyone is clear, then **hold both Start buttons**. After a second the servos get power and the fold begins. Keep holding until the last panel is flat, about 17 seconds.

After any stop, lay the panels flat by hand and repeat from step 5. A panel left up would snap down when power returns.

## Stage 3: Cut the wood

Cut across the 61 cm width of the 61 × 122 cm plywood sheet. This uses about 121 cm of it, so measure carefully and use a thin blade.

| Piece | Size (mm) | Qty |
|---|---|--:|
| Row | 599 × 206 | 2 |
| Middle panel | 199 × 206 | 1 |
| Flap | 199 × 202 | 2 |
| Base | 610 × 490 | 1 |
| Stiffener strip | 599 × 20 | 4 |

From 25 × 25 mm pine strip, cut two **hinge rails** 760 mm long and two **outer rails** 600 mm long.

### Notches for the flap servos

These fit the printed brackets in Stage 5. Print and try one set before you cut.

- **Middle panel:** centred on the left and right edges, 62 mm along the edge × 42 mm deep.
- **Each flap:** centred on its hinge edge, 62 mm along the edge × 45 mm deep. The folded flap would otherwise land on the servo.

Sand every edge that touches cloth, then varnish the top faces.

## Stage 4: Assemble the board

1. Glue two stiffeners **on edge** under each row, running its full length, 35 mm and 180 mm from the hinge edge.
2. Glue the two hinge rails to the base, left to right, 103 mm either side of the centre. They stick out equally at each end to carry the row servos.
3. Glue the outer rails to the base 220 mm either side of the centre. Let the glue dry, turn the base over, and drive a #8 × 1 in screw up into each rail at four places, measured left and right from the middle:
   - hinge rails: 120 mm and 270 mm
   - outer rails: 80 mm and 240 mm

   Drill 4.5 mm through the base and 2.5 mm into the rail, and countersink the base. Stick a rubber foot under each corner, then stick felt on top of the outer rails.
4. Rest the middle panel on the hinge rails, but **don't screw it down yet**. The flap brackets go on first, in Stage 5. The flaps and rows only ever rest on the rails.
5. Fit the hinges on the **top** face with the barrel upward:
   - collar row and hem row: one 190 mm length each, joining them to the middle panel
   - each flap: two 65 mm lengths, one on each side of the servo notch

   Use #4 × 1/4 in screws, **no longer**: the panels are 6 mm thick and lie on the rails. Drill 1.5 mm pilot holes 4 mm deep, with tape on the bit as a depth mark. Put four screws in each leaf of the 190 mm lengths and three in each leaf of the 65 mm lengths. The cut pieces won't have enough holes, so drill 3 mm ones and countersink them until the heads sit flush.
6. In each 190 mm length, drill four more countersunk 3 mm holes in the **middle panel's** leaf, within 75 mm of its centre. Leave them empty. They take the screws that hold the middle panel to its rails in Stage 5.
7. Where a row hinge's leaf would overlap a flap hinge's leaf at a corner, file or snip the corner off.

Don't tape over the hinges yet.

**Check, by hand:** each part lifts, folds right over and lies flat again without rubbing. Leave about 1–2 mm between neighbouring panels.

### Screws for this stage

| Screw | Qty | For |
|---|--:|---|
| #8 × 1 in (4 × 25 mm) countersunk wood screw | 16 | Base to rails, from below |
| #4 × 1/4 in (3 × 6 mm) countersunk wood screw | 40 | Hinges: 16 for the rows, 24 for the flaps |
| #4 × 3/4 in (3 × 20 mm) countersunk wood screw | 8 | Middle panel to its rails, used in Stage 5 |

These sizes come from the drawing and a rough strength estimate, not a test. Try the hinge screws in a scrap of the same plywood first. The tip must not come through.

## Stage 5: Print the brackets and mount the servos

The parts are in `brackets/`. The 3D design (not in this repository) shows them in place, and its **Build it** tab animates the assembly.

| Part | Qty | Job |
|---|--:|---|
| `row_bracket` | 2 | Sits over a trimmed rail end and holds a row servo |
| `flap_bracket` | 2 | Bolts under the middle panel and holds a flap servo in its notch |
| `panel_arm` | 4 | Joins a servo horn to its panel |
| `tab_strap` | 4 | Holds the end of an arm under its panel |
| `servo_guard` | 2 | Fills the pits around a flap servo |
| `flap_guard` | 2 | Closes a flap's notch from underneath, and moves with the flap |

`servo_brackets_plate_1.3mf` and `servo_brackets_plate_2.3mf` have all 16 pieces laid out with print settings. Use PETG, about 225 g in total. Only the two servo guards need supports, and the files turn those on. Keep the pieces the way round they are in those files, because they are weaker printed another way up.

### Measure and try one set first

The design uses the DS3225 datasheet and typical horn sizes, not your actual parts. Measure these with calipers:

| Size | Design value |
|---|--:|
| **Top of the servo to the outer face of the fitted horn** | **6.2 mm (a guess, so check this first)** |
| Horn disc | 20 mm across, four M3 holes on a 14 mm circle |
| Servo body | 40 × 20 × 40.4 mm |
| Mounting ear holes | 49.5 × 10 mm apart |

If yours differ, change the sizes in the 3D design and export again. Then print one flap bracket, one arm, one strap and one servo guard, and try them on a servo before printing the rest.

### Screws

| Screw | Qty | For |
|---|--:|---|
| M4 × 20 with washer and lock nut | 12 | Row servos, and the lower holes of the flap servos |
| M4 × 25 button head with lock nut | 4 | Upper holes of the flap servos, through the guards |
| M3 × 10 button head with thin washer | 16 | Arms to horns. The tips must not touch the servo |
| M3 × 25 countersunk with washer and lock nut | 16 | Flap brackets and straps |
| M3 × 16 countersunk with lock nut | 8 | Notch plates (`flap_guard`) |
| 4 × 20 countersunk wood screw | 4 | Tops of the row brackets |
| 3.5 × 12 wood screw | 4 | Sides of the row brackets |

### Fit the horns on the bench

Do this now, because the board blocks each horn's centre screw later.

1. On all four `panels[]` lines, change the two angles to `4, 172` (or `176, 8` if you swapped them in Stage 2) and upload. Leave the last two numbers alone. This leaves room to adjust.
2. Do a safe start and let one full cycle finish. Every shaft ends at its flat position.
3. Unplug the 6 V supply. Without turning the shafts, lay each servo on its side and push its horn on at the nearest tooth, with the four holes in an **X**, not a +.
4. Fit the centre screws. Don't turn the shafts afterwards.

### Assemble

1. Lift the middle panel off the rails. Put each flap bracket's posts up through its notch from below, then drill 3.4 mm through the slots and bolt it on. Countersink the top so the heads sit flush.
2. Lower the flap servos in and line each shaft up with its hinge pin. Tighten an M4 × 20 screw in each **lower** hole. Leave the upper holes empty.
3. Hold each `flap_guard` under its flap against the wood, with its cut-back side facing the arm. Drill 3.4 mm, countersink the top and bolt it on.
4. Hold each arm's tab under its panel and bolt a strap over it. Screw the flap arms loosely to their horns. Leave the row arms hanging.
5. Drop a `servo_guard` over each flap servo, with its slot over the horn's hub. Put an M4 × 25 screw through the guard into each **upper** hole, swinging the flap up by hand to reach the outer one.
6. Cut the top **10 mm** off two rail ends, starting level with the edge of the board: the collar rail's left end and the hem rail's right end.
7. Lower the middle panel onto its rails. Through the empty holes in the row hinges, drill 2 mm pilot holes and drive in the eight #4 × 3/4 in screws. They go through the panel into the rails. Then cover the hinge leaves and screw heads with smooth tape so cloth can't snag.
8. Fit a row bracket over each trimmed end. Drill 2.5 mm pilot holes for its screws.
9. Slide the row servos down behind their arms, line up the shafts with the hinge pins, and tighten.
10. Run each flap servo's lead **straight down** through the notch to the base, then clip it every 5-8 cm. It must not reach the arm, the moving flap or the rows. Clip the row servos' leads to the rails.
11. With each panel flat, tighten the two arm screws you can reach. With the power unplugged, fold it over by hand and tighten the other two.

Each shaft must line up with the **centre of the hinge pin**, about 2 mm above the wood. If it's off, the panel binds. The flap servos stick up about 12 mm above the wood, so file any sharp edges on the guards smooth. Don't put tape or a cover on top of them, because the rows pass too close.

**Check, by hand with the power unplugged:** fold every part slowly right over and back, one at a time. Nothing should rub, and the horns and arms must not touch the guards. A folded row passes only about 2.6 mm above the flap servos.

### Mount the electronics and buttons

1. Put the ESP32, relay, current sensor, fuse and capacitor in a closed, non-flammable or flame-retardant box. Clamp every cable where it enters.
2. Screw the box, the E-stop and both Start buttons to a board or table edge at the hem end, outside the panels' reach.
3. Fix the Start buttons **at least 30 cm apart**, so one hand can't press both. Put the E-stop between them.

**Check:** tug every cable. Nothing should move inside the box, and no lead should touch a moving part when you fold by hand.

## Stage 6: Set the angles and jam limits

### Angles

1. Do a safe start and let one full cycle finish with no shirt.
2. If a panel isn't flat, **unplug the 6 V supply**, loosen its arm screws and use the arm's slots, which allow about 7° either way. Beyond that, move the horn by one tooth.
3. Do a safe start and run another empty cycle. Let go of a button at once if anything rubs or strains.

**Never let a panel travel more than 172°.** Beyond that, a folded row hits the flap servos. The travel is the difference between `flatDeg` and `foldedDeg`, so `4, 172` is 168°. The program refuses to run with more than 172° of travel.

| If you see | Do this |
|---|---|
| Panel stops slightly above flat, or presses into the rail | Change `flatDeg` 1–2° at a time |
| It stops with `JAM` though nothing is in the way | Check for rubbing by hand first. If there is none, set the jam limits below |
| Panel strains, buzzes, or squeezes the shirt against a servo | Move `foldedDeg` 2–3° closer to `flatDeg` |
| Panel stops well short of folded | Move `foldedDeg` 2–3° further away, up to 172° of travel |
| Panel tries to turn down into the base | Let go at once. The direction is wrong; go back to Stage 2 |
| A bracket flexes, creaks or cracks | Let go, unplug, find what is blocking the panel, and reprint the part |

**Check:** ten empty cycles in a row with no rubbing, buzzing or restarts, and servos you can still comfortably touch afterwards.

### Jam limits

The last two numbers on each `panels[]` line are the most current, in milliamps, that panel may draw while **raising** and while **lowering**. The ones in the program are guesses. Lower limits react sooner and press less hard.

1. Run ten empty cycles with the Serial Monitor open. After each panel it prints a line like `highest mA, raising: 640 (limit 1300), lowering: 310 (limit 700)`.
2. For each panel, take the highest raising and lowering numbers from all ten cycles.
3. Set each limit about **30%** above its number, and at least 100 mA above it. For the example: 830 and 410. Upload.
4. Run ten more empty cycles.

If a guess is too low, the board stops with `JAM` before it finishes. Check by hand that nothing rubs, then raise that limit by 100 mA at a time. The program refuses anything above 1600 mA, because a stalled servo may draw only about 1.9 A. If a panel needs more than that, it's too heavy or it's binding: fix that instead.

**Check:** ten empty cycles with no false stops. Set the limits again after changing a speed, an angle, a servo or the power supply.

## Stage 7: Test every way of stopping

### Buttons and E-stop

With no shirt, during each of the four folds, try each of these: let go of the left button, let go of the right button, and press the E-stop (ask someone else to press it, standing clear).

**Check, every time:**

- the servos lose power at once and `STOPPED` is printed
- nothing moves again until you have reset it **and** held both buttons
- holding Start with the E-stop in does nothing
- holding only one button does nothing

### Jams

**Never use a hand or finger for this.** Use a rolled towel and a soft 1 kg bag, such as rice. Stay behind the Start buttons and be ready to let go.

1. **Lowering:** put the rolled towel, about 6 cm thick, on the middle panel. Run a cycle. The collar row should come down on it and stop. Unplug the 6 V supply, then lift the row off.
2. **Raising:** lay the bag on the outer half of the collar row while it's flat. Run a cycle. The row should stop soon after it starts to lift.
3. Repeat both for the hem row and each flap. To reach a later panel, ask a helper to place the towel or bag while the board is **unplugged**, and temporarily move that panel's line to the top of `panels[]`. Put the lines back afterwards.

**Check, every time:** it prints `STOPPED: JAM`, the servos go limp, and nothing moves again until you have reset it and held both buttons. If a flap lifts the bag without stopping, try a lower limit. If a panel keeps pushing on the towel, let go and lower its limit. If it still doesn't stop, don't use the board.

A towel this thick is a big, soft blockage. Passing doesn't show that the board would stop for something thin or close to a hinge.

Lay the panels flat by hand before each reset. If any check fails, unplug it and don't use it.

## Stage 8: Fold shirts

1. Lay a T-shirt face down, collar on the collar row and centred left to right.
2. Fold in the sleeves and anything over the edge. Keep cloth away from the row servos.
3. Smooth it, take your hands away, then hold both Start buttons until the last panel is flat.

Fold the same shirt ten times and note each result:

| Run | Shirt | Folded neatly? | Packet size | What went wrong |
|--:|---|---|---|---|
| 1 | | | | |
| 2 | | | | |

Then try a thin shirt, a thick one, a small and a large.

| Problem | Try |
|---|---|
| Shirt slides or is thrown | Raise `LIFT_MS_PER_DEG` from 12 to 16 |
| Fold springs open | Raise `PRESS_MS` from 400 to 800. You then hold the buttons a little longer |
| Panel drags the shirt back as it returns | Raise `RETURN_MS_PER_DEG`, and smooth the surface |
| Thick shirt strains a servo, or stops with `JAM` | Lower `foldedDeg` by 5° (raise it if swapped). Don't raise the jam limit to get past it |
| `the current sensor stopped answering` | Shorten the SDA and SCL wires, and keep them away from the servo wires |
| `the servos have power with the relay off` | Unplug the 6 V supply. The relay may be stuck on, so replace it. A slow drain could also do this: if a meter shows it falling to 0 V, wait and retry |
| ESP32 restarts during a fold | Check the shared GND, the capacitor and the wire thickness |

**Finished when** at least 9 of 10 folds are neat. That is a suggested target; choose your own if you have one.
