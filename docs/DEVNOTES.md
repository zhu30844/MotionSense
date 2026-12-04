# Development notes

Last edited: 2026-12-05

What working on this board has taught, recorded because each item cost time
to find: the bugs that present as something else, what the CPU's speed really
is, and what is still unexplained. How to connect to a board, push to it and
reflash it is in [`manual/`](manual/README.md).

## Bugs worth remembering

Each of these presents as something other than its cause.

| Symptom | Cause | Fix |
|---|---|---|
| Build fails in the app stage after ~20 min, `output/image` half populated | Go stamps VCS info by running git, which fails under `safe.directory` when the build user does not own the checkout | `-buildvcs=false` — `70d750e` |
| `/mnt/sdcard` never mounts, no daemon starts, nothing explains why | Card's ext4 carries `orphan_file` (e2fsprogs 1.47+); the 5.10 kernel cannot mount it read-write, and the auto-mount rule asks for read-write | `tune2fs -O ^orphan_file` — see design/sd-card.md |
| Card enumerates on reseat but not at boot | Vendor dts sets `non-removable`, so the core scans once and never uses the card-detect pin; this card does not answer at the first probe frequency | dts omits it — `c5aaf49be2` (SDK) |
| First `.ts` of a session fails with `MEDIA_ERR_DECODE`, later ones play | Encoder does not necessarily return an IDR first, and libhls opens a segment on whatever it is given, producing a first segment with no SPS/PPS | Drop frames until the first keyframe — `ab8af80` |
| Daemon exits at start with `can't load library 'librockchip_mpp.so.1'` while the file is present | RPATH resolves the daemon's own NEEDED entries but not `librockit.so`'s | `LD_LIBRARY_PATH` in the init script — `aaf319bb67` (SDK) |
| Clicking a past date returns 500 and a JSON parse error | Day with no `EventLogs.db`; `mode=ro` fails on a missing file | Empty day is 200 with no segments — `dc48835` |
| Overlay reads "Streaming" but the picture is black | `<img>` still holds the connection that died with the daemon; `src` unchanged, so the browser considers it loaded | Re-request with a fresh query string — `74beb6d` |
| Clock runs eight hours ahead a minute or two into every boot, RTC correct throughout | rkipc ships its own NTP client (`[network.ntp] enable = 1`, 60 s), adds the timezone to the UTC it receives, and has busybox write that back as UTC. `RkLunch-stop.sh` at S99 cannot stop it: RkLunch starts rkipc from a backgrounded `post_chk` that waits on /userdata first, so the stop call runs before the process exists | Drop rkipc and its inis in the oem hook — `529f3537f6` (SDK) |
| Between local midnight and 08:00 the status card names yesterday as the last recording, while today's segments are on the card | Go reads TZ and /etc/localtime, never /etc/TZ, and the image ships no zoneinfo, so time.Local is UTC while the daemon names directories in local time. Today's directory then sorts ahead of Go's "today" and the future-date guard discards it | Agent parses /etc/TZ into time.Local — `8a2ee60` |
| A freshly flashed board with a blank card shows "Failed to load motion data" and the connection is dropped rather than answered | The agent opens VideoMetadata.db mode=ro at startup, which fails on a file that does not exist; the daemon only creates it on the first segment, and the nil *Storage that resulted reached the handlers and was dereferenced | Connect on first use, empty calendar while absent — `dceebcc` |
| After boot only the agent is running, the preview spins forever, `/api/status` says `frameFlow:false`, and the daemon log ends in `sqlite exec: database is locked` → `storage_init failed` | Both processes open `VideoMetadata.db` at boot; the agent has a 5 s busy_timeout, the daemon had none, so a held lock returned `SQLITE_BUSY` at once and nothing restarts the daemon | `sqlite3_busy_timeout(5000)` on the daemon's open too |
| `/sys/devices/system/cpu/cpufreq/` is empty and the CPU clock never changes, with every cpufreq driver built in | Vendor dts gives the fixed regulator `vdd_arm` a 0.8 to 1.0 V range. `reg-fixed-voltage` refuses it 0.05 s into the log (`vdd-arm: Fixed regulator specified with variable voltages`), and `cpufreq-dt` then waits for its supply for ever, silently; it is listed in `/sys/kernel/debug/devices_deferred` | Regulator and OPPs at 0.9 V — `11cf11459` (SDK) |

## The CPU's real speed

The rate that `armclk` and `scaling_cur_freq` report is a label, not the speed:

- In `rv1106_cpuclk_rates` (`sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`) every rate from 816 MHz up selects the CPU's PVTPLL, a ring oscillator whose speed follows the core voltage. Only 408 and 600 MHz come from the PLL.
- The Pro Max feeds `VDD_ARM` from a buck converter that its feedback resistors fix at 0.9 V (U4 in the schematic). Software cannot change it, so the oscillator has one speed.
- That speed is about 1290 MHz: the oscillator's counter (GRF offset 0x4001c, in MHz) reads 1281 to 1300, and a loop timed against the 600 MHz setting gives the same.

With cpufreq working (`11cf11459`, SDK) the governor is ondemand: it drops to 408 or 600 MHz under light load, and nothing is faster than before. The measurements, and how this was found, are in [the post on CPU frequency](blog/cpu-frequency.md).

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
