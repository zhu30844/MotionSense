# Baseboard r0.1: design review

English | [简体中文](REVIEW-r0.1_cn.md)

Last edited: 2026-12-07

What a review of the first baseboard found on 2026-12-07, after the board
had been made and tested once: the design files went through a set of
analyzers, each part was held against its manufacturer's datasheet, and what
could be read on the assembled board was read. What was decided when the
board was designed is in [DESIGN-r0.1.md](DESIGN-r0.1.md); what the bench
test measured is in [TEST-r0.1.md](TEST-r0.1.md). Every finding here that is
still to be settled has an issue, named beside it.

## Result

Nothing was found that stops the board working. KiCad's rule checks are
clean, the schematic and the board agree, the fabrication files are
complete, and the pins of every chip that has a datasheet match it. Four
findings ask for a measurement or a change in the next revision, and ten
smaller ones are listed after them. The analyzers reported 22 errors; none
of them stood as an error once it was looked at, and the reasons are in a
table below.

## How it was done

- KiCad 10.0.8: `kicad-cli sch erc`, and `kicad-cli pcb drc
  --schematic-parity`.
- The analyzers of the kicad-happy plugin, version 3.0.2, on a copy of the
  project outside the repository: schematic, board, the two against each
  other, an EMC screening, thermal, and the Gerber files in `fab/`. Nothing
  they write is committed.
- Its simulation benches under ngspice 45.2, for the dividers and the
  button filters.
- Datasheets fetched by LCSC number: 38 of the 40 parts. The two that did
  not come are the humidity sensor and the green LED.
- On the assembled board, registers read with `io` over ssh, and a plug
  test with VIN and the servo signal pins logged.

Each finding says what it rests on: a datasheet with its page, the design
files, a reading on the board, or reasoning that nothing has confirmed yet.

## Findings

### The servo rail cannot be switched

[Issue 85](https://github.com/zhu30844/MotionSense/issues/85)

Seen on the bench, on two boards powered from 12 V alone: both servos kick
once when 12 V is connected.

What the files and the board say:

- Both regulators take their enable from one net, `UVLO`: `buck()` in
  `gen_sch.py` ties pin 5 of U1 and of U2 to it. The servo rail therefore
  comes up with the system rail, about 5 ms after VIN passes the threshold
  (the soft start of the TPS54302, datasheet page 10), and stays on while
  the board is on. Nothing the SoC does can turn it off.
- The SoC needs seconds to boot. Until a PWM channel is first enabled the
  two signal pins are not PWM outputs at all: the vendor's driver,
  `sysdrv/source/kernel/drivers/pwm/pwm-rockchip.c` in the SDK, selects the
  pin function in `rockchip_pwm_apply()` only when a channel is enabled,
  and `rv1106.dtsi` names the pin state `active` for that reason. Before
  that they are inputs with the SoC's pull-down, which is 16 to 43 kohm
  (RV1106 datasheet, page 27).
- On the board on 2026-12-07, 49 hours after it booted: both pins were GPIO
  inputs with the pull-down on and read low, and no PWM channel was
  exported. The agent has no servo code yet.
- `SERVO_PAN` and `SERVO_TILT` have a 330 ohm series resistor and no
  pull-down on the board. While the SoC's own 3.3 V is still rising nothing
  holds them.

So the servos get power and no pulse. Three causes fit: the servo's own
start, which an analog servo shows when it is powered with no pulse; a
disturbance on the signal lines while the SoC's rails rise; and the rail
starting more than once as the plug's contact bounces, since the `UVLO`
node has no capacitor.

The analyzers' estimate of 2.66 A into the servo rail's capacitors assumes
a soft start of 1 ms. With the datasheet's 5 ms it is 0.53 A for 514 uF,
against a current limit of 4 A at least, so the regulator is not what
restarts.

A plug test the same day, with the board kept up on USB, is in
[TEST-r0.1.md](TEST-r0.1.md#plug-test-on-2026-12-07). At each of eight
arrivals of 12 V, VIN rose once and stayed up, and with the lines left as
they are after boot neither signal pin saw an edge. That speaks for the
first cause and against the third. The second is not excluded for a start
from 12 V alone, where the SoC boots with the servo rail already up.

The test was also to show whether the kick is still there with 1500 us
pulses already running. What the servos did in that round was not observed
reliably, so it is open, and it decides the change below: connect 12 V
with the pulses running and watch. If the servos stay still, the order of
power and pulses is the cure. If they kick, look at `V_SERVO` on a scope
and try a slower rise.

Others report the same of hobby servos, mostly of analog ones, and the
ES08MA II is sold as analog. People who make servo controllers answer that
most servos twitch when power is connected, also with no signal, and that
what a servo does then depends on its model:
[a servo that kicks at start-up](https://forum.pololu.com/t/rc-servo-kicking-at-start-up/1803),
[servos that jump on start-up](https://forum.pololu.com/t/can-i-stop-servos-jumping-on-startup/19207),
[servos that twitch when powered](https://synthiam.com/Community/Questions/Servos-twitch-when-powered-19597).
On the cure the reports differ. Switching the servos' power on after the
controller is sending a position
[removed it for one person](https://forum.pololu.com/t/servos-surge-on-start-up-my-solution/7659).
[Another](https://forum.arduino.cc/t/under-power-a-servo-at-startup-to-partially-solve-servo-jump-twitch-problem/474504)
saw the jump with the signal attached first and with no signal at all,
found 4k7 from the signal to ground no help, and got a milder jump from a
supply that gives less current. No document of the servo's maker on this
was found, only sellers' figures. So the open point has to be tried on
this servo.

For the next revision: U2's enable from a spare SoC pin with a pull-down,
so that the rail is off until firmware has the pulses running, and 10k
from each signal line to ground. Until the open point is settled, this is
known to let firmware turn the servos off and choose when they start, not
to remove the kick.

### The blue LED is driven from 3.3 V

[Issue 86](https://github.com/zhu30844/MotionSense/issues/86)

D5, the network LED, is an MHL3214UBDWT. Its datasheet, page 4, gives a
forward voltage of 3.5 V typical and 4.0 V maximum at 20 mA, and 250 mcd
at 10 mA. It is driven from a 3.3 V SoC pin through R32, 330 ohm. The
comment in `gen_sch.py` assumes a drop of about 2.8 V, which would leave
1.5 mA; at 3.0 V it is 0.9 mA. A drop that low can only hold at a fraction
of a milliampere, and how bright the LED then is depends on the part.

The LEDs were not soldered for the bench test, so nobody has seen it lit.
Solder one and look. If it is too dim, the next revision takes a colour
with a forward voltage near 2 V, or switches the LED from 5 V with a
transistor.

The red LED D6 has 1.3 mA at its typical 2.0 V and 0.9 mA at its maximum
2.4 V. The green one, D4, has no datasheet here and was not checked.

### Hysteresis of the undervoltage lockout

[Issue 87](https://github.com/zhu30844/MotionSense/issues/87)

The note on the schematic and the design record give 9.5 V to start and
8.8 V to stop. The TPS54302 datasheet, page 10, gives the equations and
their constants: 1.22 V rising, 1.19 V falling, a pull-up current of
0.7 uA and a hysteresis current of 1.55 uA. Two enable pins share R3 and
R4, 51k and 7k5, so both currents count twice:

```
start = 1.22 * (1 + 51k/7k5) - 2 * 0.7 uA * 51k           = 9.44 V
stop  = 1.19 * (1 + 51k/7k5) - 2 * (0.7 + 1.55) uA * 51k  = 9.05 V
```

That is a hysteresis of 0.39 V at VIN, and the battery sees both about a
diode drop higher. A 3S battery near the end of its charge recovers when
the load goes; if it recovers by more than the hysteresis the regulators
start again, and stop again under load.

The design record used 1.23 V and 1.16 V for the pin. Which numbers the
parts on the board follow is not known. A bench supply turned slowly up
and down, with a meter on VIN, gives both thresholds. For more hysteresis,
a larger R3: its product with the hysteresis current is the larger part.

At the 24.4 V the input TVS clamps to, the enable pin is at 3.13 V, under
its limit of 7 V.

### The servo rail on an inner layer

[Issue 88](https://github.com/zhu30844/MotionSense/issues/88)

`V_SERVO` runs 52 mm on the inner layer In2 as one track 1.2 mm wide, and
`5V_BASE` runs 81 mm beside it the same way. By the IPC-2221 formula for
inner layers:

| Inner copper | Resistance of the servo track | Current for a 10 C rise | For 20 C |
|---|---|---|---|
| 0.5 oz | 43 mohm | 0.83 A | 1.12 A |
| 1 oz | 21 mohm | 1.36 A | 1.85 A |

Two stalled servos draw more than either. The voltage lost is small; what
counts is the heat in a stall that lasts. The weight of the inner copper in
the order was not written down, and the usual four-layer build has 0.5 oz
inside.

The two tracks also cut the 3.3 V plane on In2 in two places. The ground
plane on In1 has no track in it and is 93 % copper.

To settle: find the copper weight in the order and write it into the design
record. For the next revision, a servo track of 2.5 mm or more, or a pour.

## Smaller findings

| Finding | Rests on | Issue |
|---|---|---|
| No power rail has a test point. The board has two, on SDA and SCL of I2C3: 2 of 65 nets. `VIN`, `5V_BASE`, `VSYS`, `V_SERVO` and `3V3_B` can only be reached on part pads, which is why the bench test did not measure them | Files | [issue 89](https://github.com/zhu30844/MotionSense/issues/89) |
| With the power button off, a connected battery is still drained: 0.36 mA at 12.6 V, 0.26 mA at 9.0 V, through R3 and through R1 with R2. Nothing stops the battery going below its safe voltage. The design record says about 0.3 mA | Files | [issue 90](https://github.com/zhu30844/MotionSense/issues/90) |
| The humidity sensor U6 has copper on all four layers around it and no slot or keep-out, so the board's warmth reaches it. It is 59 to 77 mm from the regulators and the Pro Max, which is the right corner. How far its reading is off was not measured | Files; the rest is reasoning, its datasheet did not come | [issue 91](https://github.com/zhu30844/MotionSense/issues/91) |
| The board has no fiducials. The assembly went through without them | Files | [issue 92](https://github.com/zhu30844/MotionSense/issues/92) |
| The schematic carries LCSC numbers and no manufacturer part numbers: 0 of 44 lines. Whether a part is still made cannot be looked up from it | Files | [issue 93](https://github.com/zhu30844/MotionSense/issues/93) |
| The card slot is touched by the user and its lines have no ESD protection | Files | [issue 94](https://github.com/zhu30844/MotionSense/issues/94) |
| `SD_D0`, `SD_D2` and `SD_D3` change to the back of the board, where the layer beneath them is the 3.3 V plane the two power tracks cut. `SD_D0` runs 36 mm there. At 50 MHz the bench test saw no CRC error | Files; [TEST-r0.1.md](TEST-r0.1.md) | [issue 95](https://github.com/zhu30844/MotionSense/issues/95) |
| U2 has a 470 uF electrolytic beside the 44 uF of ceramics the datasheet's table gives for 5 V. Its estimate of the crossover frequency assumes ceramics: 22 kHz for 44 uF, 1.9 kHz if all 514 uF counted. The servos swept without a reset on the bench; the loop was not measured | Datasheet, pages 16 and 17 | [issue 96](https://github.com/zhu30844/MotionSense/issues/96) |
| The resettable fuse F1 withstands a fault of 40 A at 24 V. A 3S lithium battery can give more into a short | Datasheet of the BSMD1812-300-24V, page 3; the battery's side is reasoning | [issue 97](https://github.com/zhu30844/MotionSense/issues/97) |
| U3 in its SOT-25 package warms 31 C at 100 mA and 63 C at 200 mA, at 184 C/W. What the card draws while writing was not measured | Datasheet of the AP2112, page 3 | [issue 98](https://github.com/zhu30844/MotionSense/issues/98) |

Two more, without an issue: the decoupling capacitor of U4 is 5 mm from it,
and the TVS D2 has one ground via beside it.

## What the analyzers reported that is not a fault

| Reported | Why it is not |
|---|---|
| EMC, 14 errors: a signal has 50 to 79 % of a reference plane under it | The ground plane on In1 is whole. The gaps are 3 to 7 mm beside connector pads, and the two power tracks on In2. What is left of it is in the findings above |
| EMC, 11 warnings: no ground via where a signal changes layer | I2C, the buttons and the servo signals are slow. The three card lines are in the table above |
| EMC: C12, C15, C22 and C25 are far from a via | They are the bootstrap and feed-forward capacitors, not decoupling |
| EMC: `SD_CLK` passes near J10 and J3 | J10 is the card socket and J3 the socket of the Pro Max |
| EMC: switching harmonics between 30 and 88 MHz | A general remark. The TPS54302 spreads its spectrum |
| Board, 6 errors: D4 to D6 and J1 reach over the edge, J3 and J4 are at it | By design: the LEDs look out through the front wall, the jack sits in the wall, and the Type-C end of the Pro Max has to reach the front. KiCad's edge clearance passes |
| Board, 1 error: no fiducials | True, and the assembly went through. Kept as a smaller finding |
| Schematic, 1 error: no manufacturer part numbers, so not ready to build | The board is assembled from LCSC numbers and was built. Kept as a smaller finding |
| Schematic: `3V3_CORE`, `VBAT` and `VIN_OR` have no source | Each comes in through a connector |
| Schematic: JP1 is open | It is the 6 V option |
| Schematic: no decoupling on the VBAT pin of U4, nor on `3V3_CORE` at U3 | The DS3231 datasheet, page 9, needs none when I2C is idle on the cell, and here its pull-ups are off then. `3V3_CORE` is only the enable of U3 |
| Inrush of 2.66 A into the servo rail | It assumes a 1 ms soft start; see the first finding |
| Simulation, 1 warning: the feedback of U1 is 3.5 % from its reference | It took the name `5V_BASE` for 5.0 V. The rail is set to 5.18 V |
| Gerber: 188 paste openings against 380 copper pads | The copper count includes through-hole pads and vias. The board has about 190 surface-mount pads |
| Cross-check: two pins of J1 are unprotected | The TVS D2 is on `VIN`, behind the fuse |

## Checked and found right

- Parts: 216 symbols less 125 power symbols is 91, the analyzer's count.
  The board has 95 footprints; the four more are the mounting holes.
- KiCad: no ERC violation; 13 DRC warnings, all silkscreen; nothing
  unconnected; schematic and board in step.
- Gerber: eleven layers and two drill files, aligned, 100 by 72 mm, 106
  vias as in the board file.
- Simulation: 18 benches, 13 passed, 1 warned (in the table above), 4 gave
  values only. The dividers and the button filters are within 0.3 % of the
  arithmetic.
- Pins against the manufacturers' datasheets:

| Part | Checked | Result |
|---|---|---|
| U1, U2, TPS54302 | 1 GND, 2 SW, 3 VIN, 4 FB, 5 EN, 6 BOOT (page 3) | As drawn |
| U3, AP2112K-3.3 | SOT-25: 1 VIN, 2 GND, 3 EN, 5 VOUT (page 2); enable high from 1.5 V (page 4) | As drawn |
| U4, DS3231SN | Pins 5 to 12 to ground, 14 VBAT, no pull-up on RST (page 9) | As drawn |
| U5, 24AA02E48 | SOT-23-5: 1 SCL, 2 VSS, 3 SDA, 4 VCC (page 1) | As drawn |
| J10, DM3AT | Pins 1 to 8 and the detect switch, which is normally open (pages 1 and 3) | As drawn; the device tree pulls the detect pin up |
| BT1, cell holder | The positive pad is beside the 1.4 mm post, pads 4.4 mm long (drawing) | As drawn; no cell was ever fitted |
| U6, SHT40 | No datasheet | Not checked; it answers on the bench |

- The regulators follow the 5 V row of the datasheet's table: 10 uH, 44 uF
  of ceramics, 100k, and 13k with 68 pF where the table has 13.3k and
  75 pF. That gives 5.181 V, and 5.975 V with JP1 closed.
- The inductor saturates at 6.5 A, above the highest current limit of the
  chip, 5.9 A.
- The card's series resistors are at the source, five lines have pull-ups
  and the clock has none.

## Not done

- Whether parts are still in production: the schematic has no manufacturer
  part numbers to ask with.
- The thermal analyzer had no power figures and did nothing. The
  temperature rises above are datasheet thermal resistance times
  dissipation.
- The servo, an ES08MA II, is not on the bill of materials and has no
  datasheet here.
- The EMC screening is a set of rules of thumb, not a test.
- The enclosure and how the board fits it were not reviewed.
- This is the first review, so there is nothing to compare it with.
