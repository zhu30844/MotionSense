# Connections

English | [简体中文](connections_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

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
