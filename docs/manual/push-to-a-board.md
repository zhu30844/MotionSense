# Pushing to a running board over adb

Last edited: 2026-12-05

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

The app is on its own partition, so iterating does not need a full reflash:

```bash
./rkflash.sh oem
```

`rkflash.sh` also accepts `boot`, `rootfs`, `userdata`, `uboot`, `loader`,
`update`, `erase`.

Pushing the binary over adb and restarting the service is faster still, and
is what `./ms deploy` does.
