# The clocks

English | [简体中文](clocks_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-11

This is a design, agreed on 2026-12-11 and not built: the baseboard's clock
is not used by the image yet. It says where the time comes from when a board
has two clocks, one or none that can be believed. What is to be done is
listed [at the end](#to-do), and is
[issue 109](https://github.com/zhu30844/MotionSense/issues/109). How the
local time is worked out from the clock is in [timezone.md](timezone.md).

## What a board has

| Clock | Where | How good |
|---|---|---|
| `rockchip-rtc` | In the SoC, on every board | Poor. About two minutes a week was measured before the baseboard was drawn, as [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md) records. On 2026-12-11 a Pro Max was 74 s behind a computer; when it had last been set is not known |
| DS3231SN, with a CR1220 cell | On the baseboard, at 0x68 on `i2c3` | Within 2 ppm from 0 to 40 C by its datasheet, about a minute a year |

Today the kernel reads the SoC's clock once at boot, as `rtc0`: that is
`CONFIG_RTC_HCTOSYS_DEVICE`, fixed when the kernel is built. The system's
time then runs by itself, and nothing corrects it: the image has no ntpd.
`./ms time` sets the system's time and writes it to `rtc0`.

The DS3231 is out of reach of the image: the device tree opens its bus and
does not name the chip, and the kernel is built without its driver,
`CONFIG_RTC_DRV_DS1307`.

## One clock is believed

Linux gives each clock a device of its own, `/dev/rtc0` and `/dev/rtc1`, and
does not compare them. Which one sets the time has to be said.

The two are not averaged and not compared. The DS3231 is better than the
SoC's clock by two orders of magnitude, so when it can be believed the other
has nothing to add.

At boot, the first of these that holds sets the system's time:

1. The DS3231 answers and its time is valid.
2. The SoC's clock, if what it holds is not before the floor.
3. The floor: a date the image carries, no later than the day it was built.
   A board with no clock to believe then starts there and not in 2021.

The DS3231 says by itself when its time is not valid: a flag in it is set
when its oscillator has stopped, which is what losing both supplies does.
A baseboard without its cell is in that state after every power cut.

## It is chosen in user space

The kernel could read the DS3231 itself: an alias in the device tree makes
it `rtc0`. But one image runs on a core board with a baseboard and on one
without. Without the baseboard there would be no `rtc0`, the kernel would
read nothing, and the SoC's clock, now `rtc1`, would be left aside. So a
script chooses at boot, and the kernel's own reading only gives the time
until the script has run.

## Both are written

Whenever the time is set from outside, by `./ms time` today, by a browser
or by NTP later, the system's time is written to both clocks. The SoC's
clock then always holds the last time that was set, drifted since, which is
what the second step above falls back on.

## It is reported

Which clock the time came from at boot, or that it is the floor, is part of
what the agent reports. The DS3231 is a module in the sense of
[modules.md](modules.md): expected on a baseboard, and failed when it does
not answer there.

## Setting it the first time

A clock that keeps time still has to be given it once. `./ms time` is the
only way today, and it needs a computer with adb. For a user the simplest
way that needs no network is the browser's time, sent when a page is
opened. It is wanted and not designed.

## To do

- The kernel: `CONFIG_RTC_DRV_DS1307`, and a node for the DS3231 on `i2c3`
  in `rv1106g-motionsense-pro-max.dts`.
- Aliases in the device tree, so that the SoC's clock is `rtc0` and the
  DS3231 `rtc1` on every boot, whichever is found first.
- A script early in boot that chooses as above, and logs what it chose.
- The floor: where the image keeps the date, and what writes it at build.
- `./ms time` writes both clocks.
- The agent reports the source of the time.
- [decisions.md](../roadmap/decisions.md) has a row, open since 2026-11-27,
  on a board with no network starting in 2021. The floor answers it; close
  the row when the floor is built.

## Not verified

- That the driver of this 5.10 kernel refuses to read a DS3231 whose
  oscillator-stopped flag is set. If it reads it all the same, the script
  has to look at the flag itself.
- Anything on a baseboard with its cell fitted: the r0.1 boards were tested
  without one, as [TEST-r0.1.md](../../hardware/promax-baseboard/TEST-r0.1.md)
  says.
- How far a DS3231 on this board drifts. The figure above is the
  datasheet's.
