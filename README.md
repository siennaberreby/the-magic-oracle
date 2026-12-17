# The Magic Oracle

I built a touchless fortune teller. I wanted to keep the surprise of drawing a tarot card while giving the person doing the reading a say in the outcome. I use three seconds of hand movement to choose a theme and draw one of four messages from that theme.

<img src="media/demo.gif" width="300" alt="I hover my hand above my printed Oracle and receive Patience on the front screen."> <img src="media/front.jpg" width="352" alt="I placed the portrait display under the gold moon.">

[My design process](https://grey-lamb-62a.notion.site/The-Magic-Oracle-439140829f6881b9887fc2f479fd154b) · [My demo video](https://siennaberreby.github.io/the-magic-oracle/media/oracle.mp4) · [My final sketch](firmware/MagicOracle/MagicOracle.ino) · [My print files](cad)

## What I used

- One original LILYGO TTGO T-Display ESP32 with the built-in 135 × 240 ST7789 display and headers. I used the original board rather than the S3.
- One HC-SR04 ultrasonic sensor, one full-size 830-point breadboard, one 3.3 kΩ resistor and one 5.6 kΩ resistor.
- Female-to-male and male-to-male jumpers, a USB-C data cable and a computer for programming.
- A 3D printer, red filament, tape and gold decorations. I used Onshape for the enclosure and Bambu Studio for slicing.

## How I wired it

I unplugged USB before wiring. I kept all divider connections on the A–E side of the center gap. Each numbered row connects horizontally from A to E.

![My Fritzing breadboard view with the exact two-resistor divider and both ground connections](circuit/Oracle.png)

[Editable Fritzing file](circuit/Oracle.fzz) · I show rows 10–20 at a larger scale and separate the board for clarity. I used Peter Van Epp’s ESP32-TTGO-T-DISPLAY part and custom breadboard-view parts. I follow the pin labels because some of my jumpers change color at extensions.

| From | To |
| --- | --- |
| HC-SR04 VCC | ESP32 5V |
| HC-SR04 TRIG | GPIO 25 |
| HC-SR04 GND | Right G |
| HC-SR04 ECHO | A10 |
| 3.3 kΩ | B10 to B15 |
| 5.6 kΩ | D15 to D20 |
| GPIO 26 | A15 |
| Left G | A20 |

I take ECHO through the divider before GPIO 26. I calculated 5 × 5.6 / (3.3 + 5.6) ≈ 3.15 V at row 15. I keep the raw 5 V ECHO signal off the ESP32 input.

## How I programmed it

1. I used Arduino IDE 2.3.10. In Preferences I added [Espressif’s package index](https://espressif.github.io/arduino-esp32/package_esp32_index.json) under Additional Boards Manager URLs. In Boards Manager I used **esp32 by Espressif Systems 3.3.12**.
2. I connected USB-C, chose **ESP32 Dev Module** and selected the USB serial port under Tools → Port. I used the default 4 MB partition layout.
3. I uploaded [SensorTest.ino](firmware/SensorTest/SensorTest.ino) first and opened Serial Monitor at **115200 baud**. I moved a flat palm from about 10 to 25 cm above both cylinders and checked that the numbers followed it. This sketch only prints to serial. For repeated timeouts I check the shared ground, row 15 and TRIG with power disconnected.
4. For the screen I used **TFT_eSPI by Bodmer 2.5.43** from Library Manager. In the installed library’s User_Setup_Select.h I keep only the following display setup include active, commenting out the default User_Setup.h include if needed. I keep a backup before changing a working setup.

   ```cpp
   #include <User_Setups/Setup25_TTGO_T_Display.h>
   ```

5. I uploaded [MagicOracle.ino](firmware/MagicOracle/MagicOracle.ino) in place of the test. I use rotation 0 with USB at the bottom and GPIO 4 high for the backlight. If the moon does not appear I check Setup25 and the board model. Once programmed I only need USB power. I use no network or API keys.

## How I made the enclosure

I print one [body](cad/Body-USB.stl) and one [back](cad/Back-USB.stl) at 100% in millimeters. I check for 100 × 210 × 65 mm and 100 × 210 × 4.5 mm including the back lip. I recommend PLA, 0.20 mm layers, three walls and 15% infill as starting settings. I orient the decorated face down and the back cover lip up on a bed that fits 210 mm. I check the slicer preview for bridging at the sensor openings.

<img src="media/prototype.jpg" width="220" alt="I measured the breadboard with the board overhanging the end during prototyping."> <img src="media/sensor.jpg" width="220" alt="I positioned the sensor cylinders through the top of the printed case.">

I position the sensor inside the top with its cylinders pointing out through the 17.5 mm holes spaced 26 mm center to center. I keep tape clear of the openings. I flip the breadboard so the screen faces the 34 × 48 mm cutout. I route the USB plug through the cable opening and move the jumper connectors away from the display before taping the board in position. I check that the whole prompt is visible and that the cable has room to bend before seating the removable cover lip inward. I added the gold details by hand.

## How I test a reading

I wait for the moon, hold my palm within 5–35 cm and start moving when the progress bar appears. I keep my palm facing both sensor openings throughout the three seconds.

| What I do | Expected theme |
| --- | --- |
| Hold still around 15 cm | Patience |
| Lower my hand from 25 to 10 cm | Confidence |
| Lift it from 10 to 25 cm | Reflection |
| Move up and down several times | Indecision |

I use a three-sample median and treat a spread below 3 cm as still. Otherwise I look for a net change of at least 4 cm covering at least half of total travel. I ignore missing pulses and cancel after half a second out of range. I leave the fortune up for at least four seconds and require 0.8 seconds away before a new reading. I can see the filtered range, net change, travel and selected message at 115200 baud.
