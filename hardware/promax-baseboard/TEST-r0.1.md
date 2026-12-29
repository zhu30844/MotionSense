# Baseboard r0.1: bench test results

English | [简体中文](TEST-r0.1_cn.md)

Last edited: 2026-12-29

The first SMT-assembled baseboard, tested remotely on 2026-12-04 over USB from a PC next to it. Testing this way was awkward, so the board will be tested again later. A Luckfox Pico Pro Max sits on the board; the camera was connected for the recording checks.

The board ran an image built from 6ee542b (the self-test of #45, since reverted in #46), with two binaries replaced by hand: the agent (see "Recordings" below) and an AP-capable wpa_supplicant. None of today's code changes are on main.

## Passed

| Part | Result |
|------|--------|
| DS3231 RTC (0x68) | answers; time set and written back with `hwclock -w` |
| 24AA02E48 EEPROM (0x50) | answers; factory MAC 74:c9:0f:17:f3:3d |
| SHT40 (0x44) | answers with plausible temperature and humidity |
| STOP, NET buttons | rest high, read low while pressed |
| RTC interrupt line | rests high |
| VIN, USB only | 0.35 V (with the corrected formula, see below) |
| VIN, 12 V jack | 11.9 to 12.1 V |
| pwm10, pwm11 | two servos sweep on PAN and TILT, no reset during moves, quiet once the pulses stop |
| SD slot (sdio, mmc2) | SDHC at 50 MHz, 4-bit; 32 MiB read at 9.1 MiB/s; 64 MiB written at about 12 MiB/s and read back with the same MD5; no CRC errors |

The SD card was not detected at first; it had not been pushed fully into the slot.

## Not tested

- The LEDs and the OLED were not fitted, so the self-test with screen and lights never ran on a baseboard.
- Rail voltages under 12 V and the battery input J2 were not measured with a meter.
- The servos' direction was not recorded.
- No coin cell was fitted.

## Finding: VIN read high

The Pro Max has its own 10k pull-up to 1.8 V on SARADC_IN1 (its R57, 5 %), which pulls against R1/R2 (100k/10k). `bringup vin` computed VIN / 11 alone, so it read 9.6 V with nothing on the jack, and 19.8 V on a bare core board. The ADC voltage v gives:

```
Rth = 100k * 10k / 110k
VIN = 11 * (v * (10k + Rth) - 1.8 * Rth) / 10k
```

That is VIN = 21 v - 18. The values above use this formula. It was in #45, left main with the revert, and was put back by itself on 2026-12-05.

On the 12 V jack the reading is about 0.4 V above what 12 V less a diode would give. No meter was on the board, so whether that is the supply or the reading is not known: the 5 % of the pull-up alone is worth about 0.2 V at 12 V.

Read again on 2026-12-05 on the same board, with the 12 V jack and USB both in: 50 readings in a row ran from 801 to 819 counts, which is 11.57 to 12.23 V, with a mean of 12.03 V. One count is 37 mV of VIN, so a single reading is good to about 0.3 V either way. `bringup vin` now takes the mean of 64: ten runs gave 11.99 to 12.04 V. A Pro Max with no baseboard reads full scale, which is 19.8 V by either formula.

## Finding: the servos shake when 12 V is connected

Seen in 2026-12 on two assembled boards, each powered from 12 V alone: both servos kick once when 12 V is connected. The second board took the first one's place under the same Pro Max on 2026-12-07, and `bringup servo` swept both servos on it.

Read on the first board on 2026-12-07, 49 hours after it booted, with the 12 V jack and USB both in: the two servo signal pins, GPIO1_C6 and GPIO1_C7, were GPIO inputs with the SoC's pull-down on and read low; no PWM channel was exported, so nothing was sending pulses; VIN read 11.6 to 12.1 V. What in the design gives the servos power and no pulse is under "The servo rail cannot be switched" in [REVIEW-r0.1.md](REVIEW-r0.1.md#the-servo-rail-cannot-be-switched).

### Plug test on 2026-12-07

On the first board, which stayed up on USB throughout. 12 V was taken off the jack for 10 s or more and put back, eight times over three rounds that differ in what the signal lines carried. Both servos had been sent to the middle with 1500 us pulses beforehand. A program on the board read VIN through the ADC about every 1.3 ms, and in round 1 it also counted edges on the two signal pins through GPIO interrupts.

| Round | Signal lines when 12 V arrived | Arrivals logged | Lowest VIN in the 3 s after |
|---|---|---|---|
| 1 | as after boot: SoC inputs with the pull-down | 4 | 11.5 V |
| 2 | SoC outputs at low, which is 330 ohm to ground | 2 | 11.5 V |
| 3 | 1500 us pulses already running on both | 2 | 11.4 to 11.5 V |

- **VIN:** at each of the eight arrivals it went from under 2 V to over 10.5 V within 3 ms, peaked at 12.3 to 12.4 V and stayed up. The regulators stop below 9.05 V, so they did not start twice. In the 300 ms after an arrival the samples are 1.2 to 1.3 ms apart and 3.3 ms at most; a dip shorter than that would not show.
- **Signal lines:** in round 1 neither pin saw an edge: the interrupt counts stayed at 0. A spike too short or too low for the SoC's input would not be counted, and no edge was made on purpose to prove that the count works. Rounds 2 and 3 could not be watched this way.
- **The servos:** what they did in each round was passed on by someone watching the board, and part of it proved wrong, so it is not recorded. What was confirmed afterwards is the first line of this section.

So with the SoC already running, the servos kick while their supply rises once and their signal lines show no edge. That points at the servos' own answer to power arriving, and away from the rail starting twice and from a pulse out of the SoC.

Not known:

- Whether the kick is still there with the lines driven low, or with pulses already running. Rounds 2 and 3 were for that and have no observation to rely on. The second decides whether turning the rail on after the pulses would cure it.
- What the SoC's boot adds when the board starts from 12 V alone: the servo rail is up within milliseconds and the SoC takes seconds.
- Whether a slower rise of the servo rail removes the kick. That needs a scope on `V_SERVO`.

One thing about the pins came up on the way, on the image these boards run: once a PWM channel has been enabled, its pin stays in the PWM function with no pull, also after the channel is disabled and unexported, and exporting the pin under `/sys/class/gpio` as an input does not take it back. A reboot does.

### Position drift across power cycles

Reported on 2026-12-29 with the current EMAX ES08MA II servos. Each power
cycle leaves the head slightly displaced. The offset can build up over repeated
cycles. The direction and angle per cycle have not been measured.

[Hardware issue 85](https://github.com/zhu30844/MotionSense/issues/85)
tracks the initial kick.
[Software issue 141](https://github.com/zhu30844/MotionSense/issues/141)
tracks restoring the previous view as required by
[BE-7](../../docs/requirements/details.md#be-7).

## LF-WIFI(A) card (RTL8723BS) in the core board's slot

Tested to learn what the hardware can do, not as a MotionSense feature. The driver and config are on the SDK fork's `hardware-test` branch, kept as a backup and not merged.

On the baseboard's Pro Max, remotely:

- The card comes up as SDIO 024C:B723 at 50 MHz. The kernel's staging r8723bs driver works with `rtlwifi/rtl8723bs_nic.bin` linked to `rtl8723bu_nic.bin`.
- Client, to the home router: 72.2 Mbit/s link; iperf3 about 33 Mbit/s PC to board and 6 to 7 Mbit/s board to PC, varying a lot. Turning power saving off made no clear difference.
- Hotspot (channel 6, WPA2): a phone joined at -41 dBm, got 192.168.4.100, and played recordings through the web page at about 1.2 Mbit/s with no errors. AP mode needs wpa_supplicant built with `BR2_PACKAGE_WPA_SUPPLICANT_AP_SUPPORT`.
- dhcpcd also manages wlan0, alongside the script that starts the card. A `denyinterfaces wlan0` line in `dhcpcd.conf` stops that.

That hotspot ran without the fix below, so it was sending no beacons; the phone held on regardless.

Later the same day, on a second Pro Max with no baseboard, with a rooted Android phone and a workstation's Intel card as clients, 1 to 3 m away:

- **The hotspot sent no beacons.** Passive scans from the phone heard the board 0 times in 40, against 36 in 40 for a router used as control. The workstation reported beacon loss 2 s after joining and dropped every 10 to 25 s. The phone held on by probing, but TCP from the board stalled for seconds and the phone dropped.
- **Cause:** the r8723bs driver starts beaconing only when the beacon carries no WPS element, and wpa_supplicant's AP mode adds one by default.
- **Fix:** `wps_disabled=1` in the network block of the hotspot's configuration. Nothing is rebuilt.
- Not the cause, each tried: the channel, Bluetooth coexistence, the driver's power saving, the antenna count, the CPU governor, heat (a fan on the board), and a router 2 to 3 m away on channel 1.

| Hotspot, link 72.2 Mbit/s, signal -42 to -46 dBm | Without the fix | With `wps_disabled=1` |
|---|---|---|
| Passive scans that hear a beacon | 0 of 40 | 14 of 15 |
| Workstation stays joined | drops every 10 to 25 s | 111 s, beacon loss 0 |
| TCP phone to board | 33 to 37 Mbit/s, stalls, drops | 42 Mbit/s median over 120 s |
| UDP board to phone, 45 Mbit/s offered | link lost after 13 s | 45 Mbit/s for 30 s |
| TCP board to workstation (over ssh) | could not hold the link | 36 Mbit/s, steady |
| TCP board to phone | bursts, then drops | about 14 Mbit/s, dips of 1 s |

- The last row is the same with the phone's power saving on or off, and the workstation gets 36 Mbit/s in that direction, so it looks like this phone's side. Not looked into.
- As a client of the phone's own hotspot the board was stable without any fix: TCP about 19 Mbit/s out and 21 in over 2 minutes each.

How it was found, with the commands: [the post on the hotspot](../../docs/blog/wifi-hotspot-beacons.md).

## Recordings

- The newest recording would not open in the web page. `/api/recordings/{date}` listed a segment with 0 frames and no `index.m3u8`, left by two daemon restarts a few seconds apart. Any stop before the first `.ts` (power cut, crash) leaves such a segment.
- A fix that skips a segment without a playlist ran on the board and worked, but is held back and not on main.
- Busybox on the image has no ntpd, so the board started at 2021-01-01 and the clock was set by hand.
