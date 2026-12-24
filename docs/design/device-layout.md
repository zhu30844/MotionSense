# On-device layout

English | [简体中文](device-layout_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-24

```
/oem/usr/bin/MotionSense                     the C daemon
/oem/usr/bin/motionsense-agent               the Go HTTP UI/API, port 80
/oem/usr/bin/ms-syslog                       copies the system log to storage
/oem/usr/bin/ms-update                       starts an update (see Updates)
/oem/usr/share/MotionSense/fonts/            OSD font
/oem/usr/lib/                                Rockchip media libraries
/etc/init.d/S99motionsense                   start script (installed by the app build)
/etc/init.d/S97ms-syslog                     starts the log copy independently
/etc/motionsense/board.json                  board file (from the board overlay)
/userdata/update/                            update package, its result and log
/mnt/sdcard/MotionSense/config.json          configuration
/mnt/sdcard/MotionSense/motionsense.log      stderr of the vendor libraries
/mnt/sdcard/MotionSense/agent.log            agent log
/mnt/sdcard/MotionSense/system.log           kernel, daemon and other system messages
/mnt/sdcard/MotionSense/system.log.1         previous system log
/mnt/sdcard/DCIM/                            recordings
```

The font is found relative to the binary (`../share/MotionSense/fonts/`), not
by absolute path.

The start script is the app's own `S99motionsense`, the same on every board.
The app build puts it under `root/` of its output, which `build.sh` copies
into the rootfs before the overlays; an overlay that carried a copy would
replace it.

## System log

BusyBox keeps logging to RAM. Every two seconds `ms-syslog` checks for
new bytes in `/var/log/messages`. On startup it also copies the older
`messages.0` first, if present. Restarting the helper during the same boot
can therefore repeat entries. While running it finishes reading the old
file when BusyBox rotates it. The recorder never waits for the copy.

The helper uses the [board file](board-file.md) and waits for removable
storage to mount. It appends to `system.log`, calls `fsync` after each
batch and rotates to `system.log.1` before exceeding 2 MiB per file.
These two files can contain network and device details. They are created
with mode 0600. Power loss can cost the latest batch. If the card is
missing or unwritable for too long, BusyBox can rotate messages out of
RAM before the helper catches up.

## Starting up

The SDK's `S21appinit` runs `/oem/usr/bin/RkLunch.sh` at boot, a name each
app fills with its own start-up. Ours loads the camera's kernel modules by
calling the vendor's `insmod_ko.sh`, and nothing else. The vendor's `rkipc`
app, whose script used to be there, is not built: every app in `project/app`
builds only when `RK_APP_TYPE` in the board config holds a name it knows, and
ours is `MOTIONSENSE`. Left empty, that variable stops all apps being built,
this one included.

`S99motionsense` starts the two programs. Each waits for storage itself, for as long as it takes: the
daemon then creates `MotionSense/`, writes `config.json` if there is none,
and sends the vendor libraries' stderr to `motionsense.log`. The SD
card is auto-mounted by a udev rule shipped in the rootfs
(`sysdrv/tools/board/eudev/rules/61-sd-cards-auto-mount.rules`), covering
vfat/exfat/ntfs/ext2/3/4.

The two processes talk over `CFG_SOCKET_PATH`
(`/tmp/motionsense-stream.sock`), which the C daemon creates and the agent
dials for the live view's H264 frames. It is defined once, in `config.h`; both sides read
that name. Recording does not go through it, so a broken socket costs the
live view and nothing else.

Only one daemon runs. It takes a lock on `CFG_LOCK_PATH`
(`/tmp/motionsense.lock`) as it starts and holds it until it exits, however
it exits; a second copy ends at once with `is already running` and touches
neither the camera nor the card. `MotionSense --version` prints the version
and starts nothing, and any other argument ends it with a line on how it is
called. A copy started by hand while the service is stopped holds the lock
all the same: `S99motionsense start` then sees its own daemon exit five
times in a row and reboots the board, as
[supervision.md](supervision.md) has it.

A healthy boot looks like this:

```
$ /etc/init.d/S99motionsense status
MotionSense: running
agent: running
$ grep sdcard /proc/mounts
/dev/mmcblk1p1 /mnt/sdcard ext4 rw,noatime 0 0
$ tail -1 /mnt/sdcard/MotionSense/agent.log
[stream] connected to /tmp/motionsense-stream.sock
$ ls /mnt/sdcard/DCIM/$(date +%F)/00001/
00000.ts  00001.ts  index.m3u8
```

## Libraries

The binary is linked with `RPATH=$ORIGIN/../lib`, resolving to `/oem/usr/lib`
from `/oem/usr/bin`. This covers the daemon's own `NEEDED` entries but not the
transitive ones: `librockit.so` needs `librockchip_mpp.so.1` and `librga.so`,
and resolving a library's dependencies does not consult the executable's
RPATH. `S99motionsense` therefore exports `LD_LIBRARY_PATH=/oem/usr/lib`.
Without it the daemon exits at exec with `can't load library
'librockchip_mpp.so.1'`.
