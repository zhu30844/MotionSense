# Baseboard r0.1: how it was designed

English | [简体中文](DESIGN-r0.1_cn.md)

Last edited: 2026-12-07

What was decided for the first baseboard and its enclosure in the design
sessions of 2026-11-26 and 27, and why; what was checked against a datasheet
and what was only assumed; the traps met on the way to an order; and what is
still open. The circuit, the placement and the tracks themselves are in the
scripts beside this file, which say what they do. What the assembled board
did on the bench is in [TEST-r0.1.md](TEST-r0.1.md), and what a review of
the files found afterwards is in [REVIEW-r0.1.md](REVIEW-r0.1.md).

## What it is

A board the Luckfox Pico Pro Max plugs into through its two pin headers, and
the only board there is: the Pico Ultra gets none. With its enclosure it
stands on a desk, or on top of a fridge or a cabinet looking down into the
room, like a small turret. The base holds the power input, the buttons and
the temperature and humidity sensor. A pan-tilt head on top carries the
camera and a small OLED.

On the board: an OLED on the head (SSD1306, address 0x3C), a temperature and
humidity sensor, two servos, a real-time clock with a coin cell, a chip that
carries a hardware address, a second card slot, three buttons and three
lights. No 4-inch screen. No audio: the Pro Max has none.

## Decisions

| Decision | Why |
|---|---|
| 12 V in, through a barrel jack or a battery terminal. The battery is 3S lithium, 9 to 12.6 V, discharged only: nothing on the board charges it | — |
| Jack and battery each pass a diode (SS34) and join. No selector switch | A slide switch is rated 0.1 to 0.3 A and the board needs about 2 A |
| The power button is a latching push button that pulls the regulators' enable low | It carries no load current. Off still draws about 0.3 mA from a battery |
| Two buck regulators (TPS54302): 5.18 V for the system, and 5 V for the servos with a jumper for 6 V. The servos run only from the 12 V input | — |
| Under-voltage lockout for both from one divider, 51k and 7k5: starts at 9.5 V, stops at 8.8 V | — |
| 3.3 V for the board's own devices from a regulator on the baseboard (AP2112K-3.3), fed from VSYS and enabled by the Pro Max's 3.3 V. A diode sits between the baseboard's 5 V and VSYS | The owner did not want the board's devices hung on the Pro Max's 3.3 V pin. With only the Type-C cable in, the board's devices still run and the servos do not |
| The input voltage is read on SARADC_IN1 through 100k and 10k | The Pro Max's own pull-up on that pin bends the reading: the formula is in [TEST-r0.1.md](TEST-r0.1.md) |
| A real-time clock, DS3231SN, with a CR1220 cell | The SoC's own clock was measured to drift about two minutes a week. A radio clock and indoor GPS were asked about; what was recommended instead is NTP, this clock, and the browser's time as a fallback |
| A hardware address from a 24AA02E48 at 0x50, read from user space | The chip is programmed with a unique address at the factory. The address derived from the SoC's serial stays as the fallback: units of another product with this chip have read back all FF. See [ethernet-address.md](../../docs/design/ethernet-address.md) |
| The sensor is an SHT40 (0x44), behind a grille on the side away from the SoC | It replaced the AHT20 once the board was to be assembled by the manufacturer and no longer had to be soldered by hand |
| A second card slot on the SoC's second SD controller (`sdio`, GPIO2_A0 to A5, card detect on GPIO2_A6, 22 ohm in series) | A Wi-Fi card can sit in the Pro Max's own slot while an SD card is in this one. Beforehand the evidence was the SDK's device trees for two other Luckfox boards, which run a card on `&sdio` at 50 MHz and 4 bits |
| The servos are driven by PWM. The model is the EMAX ES08MA II | A servo must not jitter at rest, and on PWM the dependable way is to stop the pulses after each move. A bus servo, which holds silently, can come later on the spare UART3 header |
| Board devices are on I2C3 and the head's OLED on I2C1, a bus of its own | — |
| Three buttons on the roof, pressed downwards, under printed caps that sit below the cover: power, network, safe stop | A button on a side wall gets pressed by accident |
| BOOT is not wired to a button. The enclosure has a pinhole over it | BOOT and RESET sit about 15 mm below the roof, so it takes a paper clip |
| Three lights, 3 mm through-hole with bent legs, looking through the front wall: power, network, recording. An opening lets the Pro Max's own light show | — |
| Four copper layers | A ground plane under the regulators and the card's lines, and the servos' current |
| Assembled by JLCPCB, through-hole parts included; every part has an LCSC number | The board arrives finished. Cost was not a limit |
| The jack (C16214) is rated 1 A, under the worst case of about 1.2 A with both servos stalled | Kept as it is, by the owner's choice |

## Pins and the device tree

- Which header pin does what is the table of `J3` and `J4` in `gen_sch.py`.
  Every pin was checked against Luckfox's pinout picture and, for each
  function used, against `rv1106-pinctrl.dtsi` in the SDK's kernel.
- Pin 1 is at the Type-C end. GPIO2_A is 3.3 V; the SARADC pins are 1.8 V.
- The device tree enables i2c1, i2c3, pwm10, pwm11, uart3 and sdio. The
  vendor's include gives several of these more than one group of pins, and
  only the `m1` group may stay: i2c3's `m0` pins are GPIO2_A6 and A7, the
  card-detect pin among them; pwm11's `m2` pin is I2C3_SCL; pwm10's `m2` pin
  is UART3_RX.
- The vendor's `dht11_sensor` node claims GPIO1_C7, the tilt servo's pin, and
  is deleted.
- The BOOT key can be read while running, as key 115 on `/dev/input/event0`.
  It is meant for a factory reset by a long press. Held at power-on it puts
  the SoC in Maskrom mode.

## Parts: what was checked and what was assumed

| Part | Checked against its datasheet or drawing | Result |
|---|---|---|
| TPS54302 | Feedback 0.596 V; enable rises at 1.23 V and falls at 1.16 V | The dividers in `gen_sch.py` follow from these |
| SW1, latching switch (C5379895) | Pin 2 is the common: joined to pin 3 when out, to pin 1 when pushed in. Rated 30 V, 0.1 A | The first schematic had ground on pin 1, so "in" would have meant off. Ground is on pin 3 |
| BT1, coin cell holder (C964723) | The pad beside the 1.4 mm peg is plus | The fetched footprint's plus pad was 0.7 mm short of the drawing and was lengthened to 4.4 mm |
| SW2, SW3, tactile switches (C2837515) | The legs that leave opposite faces are joined, which are the pads 6.5 mm apart | The drawing gives no dimensions; this rests on its schematic and top view |
| J1, jack (C16214) | Rear slot on the axis is the centre pin, front slot the sleeve spring, the side pin the switch contact. Centre pin 2.0 mm, for 5.5 by 2.1 mm plugs | The footprint's pads were renumbered by hand to 1, 2 and 3 in that order |
| J2, terminal | 5.0 mm pitch (KF301) | Its wire entries face outwards |
| J10, card socket (C114218) | A Hirose push-push socket | On the assembled board the slot works: see [TEST-r0.1.md](TEST-r0.1.md) |
| 68 pF (C2171219) | 0805, C0G, 50 V | — |
| 470 µF (C2977552) | Could not be fetched | Assumed to lie like the 220 µF part in the placement list |

LCSC numbers recalled from memory were wrong several times. Each one in the
`LCSC` table of `gen_sch.py` was searched on the distributor's site and then
fetched by number with `easyeda2kicad --full --lcsc_id=<number>`, which
brings the symbol, the footprint and a 3D model. The footprints and models
taken that way are in `baseboard.pretty` and `baseboard.3dshapes`.

A search on that site is `https://so.szlcsc.com/global.html?k=<keyword>`. A
part's datasheet is at `https://item.szlcsc.com/datasheet/x/<item id>.html`,
the item id being in the search result's link to the part. After a few
searches the site sends a visitor who is not logged in to its login page.

## The scripts own the files

Nothing is drawn by hand in KiCad: an edit there is lost on the next run.

| Script | Writes | To know |
|---|---|---|
| `gen_sch.py` | `baseboard.kicad_sch` | The circuit is described at the bottom of the script |
| `gen_pcb.py` | `baseboard.kicad_pcb`, from nothing each time: outline, holes, every part in its place, captions, then the tracks | Needs KiCad's `pcbnew` module. A run takes one to two minutes. The rule limits are patched into `baseboard.kicad_pro` after saving, because saving the board rewrites that file with KiCad's defaults. They were chosen from memory to be inside JLCPCB's four-layer process and not checked against its page |
| `route.py` | Called by `gen_pcb.py` | The power path and both regulators are drawn by hand; everything else is a search on a grid with no rip-up, where a net that fails goes first on the next attempt. Only ground vias are allowed under the card socket |
| `gen_fab.py` | `fab/`, not committed: Gerber and drill files, the parts list, the placement list | See the next section |
| `bringup/` | A Go program that tests an assembled board from the board itself | Its header says how to build and run it |

Checks used throughout: `kicad-cli sch erc`, `kicad-cli pcb drc
--schematic-parity --format json`, and `kicad-cli pcb render` for pictures.
The rule check ends with silkscreen findings that belong to library
footprints, and nothing on copper.

An autorouter, Freerouting 2.6.0, was tried for comparison. It left three or
four connections open, where the script leaves none, and showed nothing
structural worth taking over.

## Ordering at JLCPCB

- JLCPCB places a part by the footprint in its own library, with that
  footprint's origin and its drawing as zero degrees. A part on a KiCad
  footprint can therefore come out turned in the placement preview: pin
  headers and the ICs did. The `JLC` table in `gen_fab.py` corrects this by
  LCSC number, and a part that is new to the board is not in it.
- Generic tables of rotations by package are wrong for this library.
- Look at the placement preview before paying.
- The order form asks for the layer order: F, In1, In2, B.
- Check that the jack's slots show as slots in the Gerber preview. They
  did.
- Drill map files were taken out of the zip.
- The parts list's header row shows up as one "abnormal part". It is
  harmless.
- The three lights stand upright in the preview. Their legs are bent by
  hand.

## Enclosure

`../enclosure/model.py` builds the base and the head with CadQuery and writes
STEP and STL files. Its header lists the printed parts and how each lies on
the bed. It takes the name of a layout: `corner`, the default, is the only
one that matches the board as placed; `front` and `middle` are kept at the
owner's request. It prints a line for every pair of parts that collide, and,
per heading, how far the camera can tilt down before its own base enters the
picture.

Sides: A is the back, with Ethernet, the jack and the battery terminal; C is
the front, with Type-C, the card slot and the lights; D has the sensor's
grille; the buttons, the pinholes and a grille over the SoC are on the roof.

How it goes together:

- Four M2.5 by 12 self-tapping screws from below clamp the floor, the board
  and the shell. Columns hang from the roof at the board's holes.
- The jack sits in a notch in the wall that is open downwards.
- The pan servo lies in a pedestal screwed to the roof, its long end to the
  front. The cables pass behind it, through the pedestal and the roof.
- The yoke turns 94 degrees each way against a stop. It is held by the
  servo's horn, an aluminium disc lying in a pocket in the yoke's plate.
- The tilt servo sits outside one arm of the yoke. The head's two halves
  close around the tilt horn and a pivot pin.
- The OLED slides up into the head from inside and needs glue or foam to
  stay.

What the model was built from:

| Thing | Numbers | From |
|---|---|---|
| Pro Max | 21 by 72 by 1.0 mm. Two header rows 17.78 mm apart, 20 pins at 2.54 mm from 22.38 to 70.64 mm measured from the Ethernet end, each row 1.62 mm in from the long edge. Ethernet jack 13.4 mm tall; on sockets its top is about 26 mm above the baseboard | Luckfox's STEP model |
| Pro Max card slot | On the top face, 13 to 18.5 mm in from the Type-C end. A card goes in from over the SoC towards Type-C, so it lies over the SoC and cannot be reached through a wall | The same |
| Camera, SC3336 version B | Board 25 by 24 by 1.2 mm, four holes on 21 by 13.5 mm, lens barrel 14 mm, 23.95 mm from the lens front to the board, 20-pin cable of 20 or 30 cm. Holes about 2.1 mm, 2.0 mm in from the sides and the top edge | Luckfox's drawing; the hole sizes and offsets scaled off it, not published |
| OLED module, 0.96 inch, 4 pins | Board 27.3 by 27.8 by 1.2 mm, four M2 holes 2 mm in from the edges, active area 21.74 by 10.86 mm starting 6.37 mm below the top edge, 2.7 mm thick | The seller's drawing |
| Servo, ES08MA II | Body 23 by 11.5 by 24 mm, holes 27.6 mm apart, tabs 15 mm above the bottom | The maker's drawing; the tab thickness and the shaft height scaled off it |
| Horn | A 15-tooth aluminium disc, 18 mm across, 2 mm thick and 3.1 mm with its hub, twelve M2 holes | The seller |

Prototypes are printed in PLA on a bed of about 220 by 220 by 205 mm.

## Open

- `DISC_SEAT` in `model.py`, how far the horn's hub ends above the servo's
  gear housing, is a guess of 1.0 mm until a disc is on a servo.
- How the OLED is held in the head.
- The camera's hole positions, scaled from a drawing.
- The drawing of what stands over the board, `OVERHEAD` in `gen_pcb.py`, is
  behind the model.
- The rule limits against JLCPCB's published ones.
- What the bench test left out is listed in [TEST-r0.1.md](TEST-r0.1.md).
