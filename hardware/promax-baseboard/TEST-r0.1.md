# Baseboard r0.1: bench test results

Last edited: 2026-12-04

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

## Finding: VIN reads high on main

The Pro Max has its own 10k pull-up to 1.8 V on SARADC_IN1 (its R57), which pulls against R1/R2 (100k/10k). `bringup vin` on main computes VIN / 11 alone, so it reads 9.6 V with nothing on the jack, and 19.8 V on a bare core board. The ADC voltage v gives:

```
Rth = 100k * 10k / 110k
VIN = 11 * (v * (10k + Rth) - 1.8 * Rth) / 10k
```

The values above use this formula. It was in #45 and left main with the revert.

## LF-WIFI(A) card (RTL8723BS) in the core board's slot

Tested to learn what the hardware can do, not as a MotionSense feature. The driver and config live on the SDK's local `hardware-test` branch, which is not pushed.

- The card comes up as SDIO 024C:B723 at 50 MHz. The kernel's staging r8723bs driver works with `rtlwifi/rtl8723bs_nic.bin` linked to `rtl8723bu_nic.bin`.
- Client, to the home router: 72.2 Mbit/s link; iperf3 about 33 Mbit/s PC to board and 6 to 7 Mbit/s board to PC, varying a lot. Turning power saving off made no clear difference.
- Hotspot (channel 6, WPA2): a phone joined at -41 dBm, got 192.168.4.100, and played recordings through the web page at about 1.2 Mbit/s with no errors. AP mode needs wpa_supplicant built with `BR2_PACKAGE_WPA_SUPPLICANT_AP_SUPPORT`.
- dhcpcd also manages wlan0, alongside the script that starts the card.

## Recordings

- The newest recording would not open in the web page. `/api/recordings/{date}` listed a segment with 0 frames and no `index.m3u8`, left by two daemon restarts a few seconds apart. Any stop before the first `.ts` (power cut, crash) leaves such a segment.
- A fix that skips a segment without a playlist ran on the board and worked, but is held back and not on main.
- Busybox on the image has no ntpd, so the board started at 2021-01-01 and the clock was set by hand.
