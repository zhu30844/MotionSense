# Development notes

Last edited: 2026-12-04

Working practices for this board, recorded because each one cost time to
establish. Build and configuration details are in [BUILD.md](BUILD.md); this
file is about the loop you work in.

## Connections

Use all three at once. They fail independently, which is what makes them worth
having.

| Link | Use |
|---|---|
| Ethernet | Preview and API. Fast, and unaffected by anything that disturbs USB. |
| USB (adb) | Flashing, `adb reboot loader`, pushing binaries, shell. |
| Serial (CP210x, 115200) | Kernel log and a shell that survives the other two. |

The serial console is not only for logs. It is the only channel left when the
rootfs cannot be read: with the SPI NAND controller timing out, `/bin/login`
itself failed to execute, so both ssh and adb were unavailable while the
console still printed.

Ethernet also serves as a second opinion on whether the device is alive. adb
reporting `offline` does not mean the board is down — see below.

## adb goes offline after the daemon is killed

Observed repeatedly on adb 1.0.41: after `killall -9 MotionSense`, USB
re-enumerates and the host's adb server keeps a stale handle. `adb devices`
shows `offline` while the board answers HTTP normally.

Recovery is `adb kill-server`, or waiting — it often returns on its own.

The same re-enumeration changes the USB network interface's MAC, so the host creates
a *new* netdev (`enxAAAA` → `enxBBBB`) and any IPv4 address configured on the
old one is gone. If USB networking stops working, check `ip -br addr` for a
renamed interface before assuming the device is at fault.

## Stop services with the init script

Use `/etc/init.d/S99motionsense stop`, not `killall -9`.

`SIGKILL` gives the daemon no chance to release the ISP or close its files,
and it is what precedes every adb drop above. During one session it also
interrupted an `adb push` mid-write, leaving a corrupt binary on the device
that segfaulted at start — the push had reported success.

A killed program is also started again within seconds, and a killed daemon
leaves the watchdog running: the board resets unless the new one is feeding
it within about 45 seconds. See [BUILD.md](BUILD.md#supervision).

## Verify a push by checksum

`adb push` reporting success is not sufficient.

```bash
adb push project/app/out/bin/motionsense-agent /oem/usr/bin/motionsense-agent
adb shell 'sync; md5sum /oem/usr/bin/motionsense-agent'
md5sum project/app/out/bin/motionsense-agent
```

## Containers as a toolbox

The devcontainer, or a throwaway image, gets you tools without installing them
on the host.

```bash
# JS syntax check with no node on the host
docker run --rm -v "$PWD/static/js":/js node:20-alpine node --check /js/app.js

# remove build artefacts owned by root
docker run --rm -v "$PWD":/x alpine:latest rm -rf /x/build-output
```

Access to `/dev` and the serial port needs `--privileged -v /dev:/dev`, which
is why the SDK devcontainer declares them. Adding your user to `dialout` is the
better answer where it is an option — the container flag hands the container
every device on the host.

Containers are sometimes the only path that works: `upgrade_tool` segfaults on
this host and runs correctly in the container. Userspace difference, same
binary.

## Bugs worth remembering

Each of these presents as something other than its cause.

| Symptom | Cause | Fix |
|---|---|---|
| Build fails in the app stage after ~20 min, `output/image` half populated | Go stamps VCS info by running git, which fails under `safe.directory` when the build user does not own the checkout | `-buildvcs=false` — `70d750e` |
| `/mnt/sdcard` never mounts, no daemon starts, nothing explains why | Card's ext4 carries `orphan_file` (e2fsprogs 1.47+); the 5.10 kernel cannot mount it read-write, and the auto-mount rule asks for read-write | `tune2fs -O ^orphan_file` — see BUILD.md |
| Card enumerates on reseat but not at boot | Vendor dts sets `non-removable`, so the core scans once and never uses the card-detect pin; this card does not answer at the first probe frequency | dts omits it — `c5aaf49be2` (SDK) |
| First `.ts` of a session fails with `MEDIA_ERR_DECODE`, later ones play | Encoder does not necessarily return an IDR first, and libhls opens a segment on whatever it is given, producing a first segment with no SPS/PPS | Drop frames until the first keyframe — `ab8af80` |
| Daemon exits at start with `can't load library 'librockchip_mpp.so.1'` while the file is present | RPATH resolves the daemon's own NEEDED entries but not `librockit.so`'s | `LD_LIBRARY_PATH` in the init script — `aaf319bb67` (SDK) |
| Clicking a past date returns 500 and a JSON parse error | Day with no `EventLogs.db`; `mode=ro` fails on a missing file | Empty day is 200 with no segments — `dc48835` |
| Overlay reads "Streaming" but the picture is black | `<img>` still holds the connection that died with the daemon; `src` unchanged, so the browser considers it loaded | Re-request with a fresh query string — `74beb6d` |
| Clock runs eight hours ahead a minute or two into every boot, RTC correct throughout | rkipc ships its own NTP client (`[network.ntp] enable = 1`, 60 s), adds the timezone to the UTC it receives, and has busybox write that back as UTC. `RkLunch-stop.sh` at S99 cannot stop it: RkLunch starts rkipc from a backgrounded `post_chk` that waits on /userdata first, so the stop call runs before the process exists | Drop rkipc and its inis in the oem hook — `529f3537f6` (SDK) |
| Between local midnight and 08:00 the status card names yesterday as the last recording, while today's segments are on the card | Go reads TZ and /etc/localtime, never /etc/TZ, and the image ships no zoneinfo, so time.Local is UTC while the daemon names directories in local time. Today's directory then sorts ahead of Go's "today" and the future-date guard discards it | Agent parses /etc/TZ into time.Local — `8a2ee60` |
| A freshly flashed board with a blank card shows "Failed to load motion data" and the connection is dropped rather than answered | The agent opens VideoMetadata.db mode=ro at startup, which fails on a file that does not exist; the daemon only creates it on the first segment, and the nil *Storage that resulted reached the handlers and was dereferenced | Connect on first use, empty calendar while absent — `dceebcc` |
| After boot only the agent is running, the preview spins forever, `/api/status` says `frameFlow:false`, and the daemon log ends in `sqlite exec: database is locked` → `storage_init failed` | Both processes open `VideoMetadata.db` at boot; the agent has a 5 s busy_timeout, the daemon had none, so a held lock returned `SQLITE_BUSY` at once and nothing restarts the daemon | `sqlite3_busy_timeout(5000)` on the daemon's open too |

## Known, not yet fixed

### cpufreq never starts; the CPU runs at one speed

Found 2026-12-04 on kernel 5.10.160. `/sys/devices/system/cpu/cpufreq/` is empty, there is no `cpu0/cpufreq`, and `armclk` reads 1104 MHz, although `CPU_FREQ`, `CPUFREQ_DT`, `ARM_ROCKCHIP_CPUFREQ` and `ROCKCHIP_OPP` are all built in.

Cause: the vendor `rv1106-luckfox-pico-pro-max-ipc.dtsi` declares `vdd_arm` as `regulator-fixed` but gives it a range of 0.8 to 1.0 V. With the range replaced by 0.9 V, cpufreq starts.

The 1104 MHz is a label, not the speed:

- In `rv1106_cpuclk_rates` (`sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`) every rate from 816 MHz up selects the CPU's PVTPLL, a ring oscillator whose speed follows the core voltage. Only 408 and 600 MHz come from the PLL.
- The Pro Max feeds `VDD_ARM` from a buck converter that its feedback resistors fix at 0.9 V (U4 in the schematic). Software cannot change it, so the oscillator has one speed.
- That speed is about 1290 MHz: the oscillator's counter (GRF offset 0x4001c, in MHz) reads 1281 to 1300, and a loop timed against the 600 MHz setting gives the same.

Fix, tried on a board but not merged: pull request 38 of the SDK fork, which carries the upstream [pull request 305](https://github.com/LuckfoxTECH/luckfox-pico/pull/305) unchanged. It sets `vdd_arm` and every OPP to 0.9 V and deletes 1296 MHz and above. Measured with it, 2026-12-04:

- `scaling_available_frequencies` lists 408, 600, 816, 1104 and 1200 MHz; the governor is ondemand.
- 816, 1104 and 1200 MHz run a timed loop in the same time, since all three are the PVTPLL. Nothing is faster than before the fix.
- Recording a still scene at 1 fps: ondemand stays mostly at 600 MHz and the CPU is 15 % busy, against 10 % with the performance governor. The SoC temperature is the same, 51 to 52 °C.
- Recording with `fps_low` set to 30: ondemand stays in the PVTPLL rates. Both governors wrote the same number of frames over 94 s, twice each, with `dropped=0`; the CPU is 26 % busy against 20 %.

So the fix gives a working governor and a lower clock under light load, with no saving in heat measured at this load. A CPU-bound job gets the same top speed as before; `performance` in `scaling_governor` restores the old behaviour.

## Unexplained

One session ended with the SPI NAND and SD controllers both timing out:

```
rockchip-sfc ffac0000.spi: wait sfc idle timeout
ubi0 error: ubi_io_read: error -5 while reading 188 bytes from PEB 413
dwmmc_rockchip ffaa0000.mmc: DTO timeout when already completed
mmc1: tried to HW reset card, got error -110
```

The agent kept answering, being already resident. A power cycle cleared it and
the next boot showed no storage errors. It followed a session with repeated
`killall -9` against a daemon that was writing to the card, but that is a
correlation, not a diagnosis. Recorded in case it recurs.

---

Written by Claude (Opus 5) while working on this board. Reviewed by ZIXUAN ZHU.
