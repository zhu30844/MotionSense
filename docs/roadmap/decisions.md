# Decisions

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from what the project's
owner decided in the sessions the dates name. Not reviewed by a person.

What was decided about the product, when and why; what was looked at and
left as it is; and what is waiting. A row says enough for the question not
to be opened again without a new reason. What is planned, in order, is in
[milestones.md](milestones.md). What was decided about the baseboard is with
the board, in
[DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md).

## Decided

| Date | Decision | Why |
|---|---|---|
| 2026-11-26 | The Pro Max and the Ultra are two products. Only the Pro Max gets a baseboard | The Pro Max is long and narrow and plugs in through its headers; nothing is drawn for the Ultra |
| 2026-11-27 | The Ultra and audio come after 2.0, with no date | Watching over USB, from a phone as well as a computer, covers how the footage is watched, and audio, which only the Ultra has, has no use yet. See [milestones.md](milestones.md#luckfox-pico-ultra) |
| 2026-11-27 | No RTSP, and nothing that needs it | Left out on purpose: the people this is built for do not need it |
| 2026-11-27 | On the USB network the board hands out the addresses, the function is NCM and not RNDIS, and there is no mDNS for now | Typing the address is acceptable; old Windows is not a concern. See [usb-network.md](../design/usb-network.md) |
| 2026-11-27 | The far end of the USB network has a hardware address without the locally-administered bit | Android needs it. Chosen over falling back after a timeout |
| 2026-11-27 | Login is root with the vendor's public default password, by password over ssh. No telnet | The owner's choice; the [README](../../README.md) states it under *Scope* |
| 2026-11-27 | Programs the image does not use are removed, all but `gdb` and `gdbserver`. The ssh client goes too, with `scp` and `sftp` | Debugging is done over adb |
| 2026-11-27 | The vendor's three overlays are out of the Pro Max image | The baseboard's pins are fixed in the device tree, and a vendor script that changes pins, time or services at boot is a second source of truth. See [luckfox-additions.md](../build/luckfox-additions.md) |
| 2026-11-27 | Temperature and humidity are recorded by the Go side, stored on the SD card and shown on the playback timeline | Settled while talking through the peripherals |
| 2026-11-27 | The user cannot switch a module off | The same talk |
| 2026-12-04 | Wi-Fi stays off `main`: the driver's configuration, the start script and the hotspot's settings are an unmerged branch of the SDK fork, `hardware-test` | Peripherals are being tried before the software that will carry them has taken shape; what was found is kept as [a post](../blog/wifi-hotspot-beacons.md), not as code |

## Looked at and left as it is

| Date | What | Why it stays |
|---|---|---|
| 2026-11-27 | `adbd` listens on TCP port 5555 on every interface, with no password. Seen again on a board on 2026-12-05 | adb is how the board is debugged, and the owner keeps it as it is. Raised twice |
| 2026-11-27 | Over adb the board calls itself "Nexus 4" | The name is fixed in adbd's source and cannot be configured |
| 2026-11-27 | The oem partition carries kernel modules for hardware the board does not have, and `modetest` | Listed and not decided. It is *Trim the image further* in [milestones.md](milestones.md#other) |

## Open

| Since | What | Waiting for |
|---|---|---|
| 2026-11-27 | The events database, and the structure of the agent, which as it is cannot carry the peripherals | The owner, who wants the structure settled first: neither is to be started without them. One proposal is on the table and not accepted: two processes as now, with the agent becoming a host for modules that share a lifecycle, state and the I2C buses, written as a design note before any code |
| 2026-11-27 | How a module's failure is handled. The owner thinks of failures in two groups: sensors, and getting the network back | The same |
| 2026-11-27 | The Ultra's board configuration still lists the vendor's three overlays | An Ultra to try it on, after 2.0 |
| 2026-11-27 | Nothing sets a date when the clock has none, now that the vendor's `S99rtcinit` is gone: a board with no network starts in 2021 | Time-keeping as a whole, to be settled with the RTC on the baseboard |
| 2026-11-26 | A host name ending in four characters of the chip's serial, so the label on the case can match it | Not built |
