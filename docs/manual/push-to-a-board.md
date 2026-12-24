# Pushing to a running board over adb

English | [简体中文](push-to-a-board_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-24

`ms`, at the top of this repository, holds the day-to-day commands. Run it
with no arguments for the list:

```
./ms status     what is running, safe mode, boot count, storage, clock
./ms logs       follow the system log, the agent's and the vendor libraries'
./ms deploy     build both programs and the web pages, push them, restart
./ms time       set the board's clock and RTC from this machine
./ms sim        the simulator and the web dev server together
```

It works from the host or from inside the devcontainer: started on the host,
it moves itself into the container. adb is only ever used from the container,
because the board belongs to whichever adb server started first, and a server
on the host would leave the container's unable to see it. If the board does
not show up, run `adb kill-server` on the host.

`ms deploy` pushes no libraries, so the device must already carry them.
Images built before the switch to buildroot-provided libraries have no
`libsqlite3.so.0` or `libcjson.so.1`, and the daemon will not start. Flash
`update.img` once on such a device, after which `ms deploy` works.

## Check the system log on the card

The image starts [the log copy](../design/device-layout.md#system-log)
separately from the recorder. In the devcontainer, check both the process
and a new message on the Pro Max:

```bash
adb shell '/etc/init.d/S97ms-syslog status'
adb shell 'logger -t ms-syslog-test "check card log"'
sleep 3
adb shell 'tail -n 20 /mnt/sdcard/MotionSense/system.log'
```

For earlier messages read `system.log.1` first, if present. The helper
and its init script ship in the oem and rootfs images respectively.
`ms deploy` leaves them alone. To test rotation and missing storage in
the devcontainer without a board, run `scripts/test-ms-syslog.sh`.

## Stop services with the init script

Use `/etc/init.d/S99motionsense stop`, not `killall -9`.

`SIGKILL` gives the daemon no chance to release the ISP or close its files,
and it is what precedes every adb drop described in
[connections.md](connections.md#adb-goes-offline-after-the-daemon-is-killed).
During one session it also
interrupted an `adb push` mid-write, leaving a corrupt binary on the device
that segfaulted at start — the push had reported success.

A killed program is also started again within seconds, and a killed daemon
leaves the watchdog running: the board resets unless the new one is feeding
it within about 45 seconds. See [supervision.md](../design/supervision.md).

## Verify a push by checksum

`adb push` reporting success is not sufficient.

```bash
adb push project/app/out/bin/motionsense-agent /oem/usr/bin/motionsense-agent
adb shell 'sync; md5sum /oem/usr/bin/motionsense-agent'
md5sum project/app/out/bin/motionsense-agent
```

## Reflashing just the app

The app is on its own partition, so iterating does not need a full reflash.
Make an update package with that partition alone and send it. The board
flashes it and comes back, with `userdata` as it was:

```bash
scripts/mk-update.sh --only oem
curl -T MotionSense-dev-1234abc-luckfox-pico-pro-max-update.tar http://172.32.0.93/api/update
```

[update-a-board.md](update-a-board.md) has the rest. Measured on a Pro Max:
20 MB, 9 s to upload, and the board answers again 48 s after the upload
began.

Do not use `./rkflash.sh oem`, or the script's other single-partition
targets. Tried on 2026-12-05 with `oem`:

- As it is, after `adb reboot loader`, it prints "parameter is invalid" and
  writes nothing: the board is in Maskrom mode and the script does not
  download the loader first. It still exits 0.
- With the loader downloaded first, by
  `upgrade_tool db output/image/download.bin`, the write is reported as
  done. On the next boot the kernel can attach neither `oem` nor `userdata`,
  the vendor's mount script formats both, and the board restarts over and
  over with no app on it. `./rkflash.sh update` brings it back, without what
  was in `userdata`.

Pushing the binary over adb and restarting the service is faster still, and
is what `./ms deploy` does.
