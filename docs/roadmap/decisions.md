# Decisions

English | [简体中文](decisions_cn.md)

[docs](../README.md) / [roadmap](README.md)

Last edited: 2026-12-20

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
| 2026-12-11 | The agent gets no mechanism for plugging modules in. Every module is compiled in; the agent keeps a state for each, runs on when one is absent or has failed, and reports the states | The modules are few and known, and the user cannot switch one off. What was missing is that a missing part must not stop the rest, and that its state can be seen. See [modules.md](../design/modules.md) |
| 2026-12-11 | A failed sensor is looked for again once a minute, and given up after five tries | The owner's numbers |
| 2026-12-11 | The board is never reset to get the network back, also when every interface is down | Recording goes on, and a reset would lose a piece of it. The watchdog belongs to recording alone |
| 2026-12-11 | `eth0` takes `10.93.0.1/24` when no DHCP server answers, so a computer wired straight to it and set by hand reaches the board. The board hands out no addresses on `eth0`. This replaces "Ethernet straight to a computer is what the USB network is for" of 2026-11-27 | A core board without a baseboard, on a charger, has the cable as its only link, and whoever uses one is taken to be able to set an address. It is one more way in for a board with a baseboard too. See [modules.md](../design/modules.md#the-fallback-address-on-ethernet) |
| 2026-12-11 | With two clocks, one is believed: the baseboard's DS3231 when it answers and its time is valid, else the SoC's, else a date the image carries. A script chooses at boot, not the kernel, and a time set from outside is written to both | The DS3231 is better by two orders of magnitude, so the other has nothing to add; and one image runs with and without a baseboard, which a clock fixed in the kernel cannot follow. Agreed and not built: [clocks.md](../design/clocks.md) |
| 2026-12-20 | 2.0 runs on the baseboard, and everything on it is part of 2.0: the two servos of the pan-tilt head, the OLED, the temperature and humidity sensor, the DS3231, the chip with the hardware address, the second card slot, the safe-stop button, the lights and the input voltage. The network button stays after 2.0 for now. This replaces "2.0 has one board and no peripheral" of 2026-12-11 | The baseboard in its enclosure is what 2.0 ships as: [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md). The list is in [milestones.md](milestones.md#the-baseboard) |
| 2026-12-20 | The agent's modules are part of 2.0. This replaces "the agent's modules come after 2.0, with the first peripheral" of 2026-12-11 | They were to come with the first peripheral, and the peripherals are now in 2.0. See [modules.md](../design/modules.md) |
| 2026-12-20 | The pan-tilt head is operated from the live page | The owner's requirement. It is [FE-9](../requirements/front-end.md#fe-9-the-pan-tilt-head-from-the-live-page) and [BE-7](../requirements/back-end.md#be-7-an-endpoint-that-moves-the-pan-tilt-head) |
| 2026-12-20 | The safe-stop button on the baseboard stops the recorder cleanly | The owner's word. It is [RUN-7](../requirements/unattended.md#run-7-the-safe-stop-button). How it is done is not designed |
| 2026-12-20 | The back end has an authentication middleware | The owner's word. It is [BE-8](../requirements/back-end.md#be-8-an-authentication-middleware). Which routes it guards and how a user logs in are not designed |

## Looked at and left as it is

| Date | What | Why it stays |
|---|---|---|
| 2026-11-27 | `adbd` listens on TCP port 5555 on every interface, with no password. Seen again on a board on 2026-12-05 | adb is how the board is debugged, and the owner keeps it as it is. Raised twice |
| 2026-11-27 | Over adb the board calls itself "Nexus 4" | The name is fixed in adbd's source and cannot be configured |
| 2026-12-11 | The daemon disarms the watchdog last, after the camera and the storage are torn down, so a daemon that crashes on its way out resets the board about 45 s later. Seen once, on 2026-12-07, and not again in four stops on 2026-12-11: [issue 100](https://github.com/zhu30844/MotionSense/issues/100) | Armed through the teardown, a stop that hangs is ended by a reset, on a board nobody is watching. Disarmed first, a crash on the way out would cost no reset and a hang would stay. A service is stopped for an update or at a desk, where one reset more costs little. See [supervision.md](../design/supervision.md) |
| 2026-11-27 | The oem partition carries kernel modules for hardware the board does not have, and `modetest` | Listed and not decided. It is *Trim the image further* in [milestones.md](milestones.md#other) |

## Open

| Since | What | Waiting for |
|---|---|---|
| 2026-11-27 | The events database, and what is left of the structure of the agent: the design note is [modules.md](../design/modules.md), and it lists [what is not settled](../design/modules.md#not-settled) | The owner, who wants the structure settled first: neither is to be started without them |
| 2026-11-27 | The Ultra's board configuration still lists the vendor's three overlays | An Ultra to try it on, after 2.0 |
| 2026-11-27 | Nothing sets a date when the clock has none, now that the vendor's `S99rtcinit` is gone: a board with no network starts in 2021 | Settled on 2026-12-11 by the date the image carries, in [clocks.md](../design/clocks.md), and not built: [issue 109](https://github.com/zhu30844/MotionSense/issues/109) |
| 2026-11-26 | A host name ending in four characters of the chip's serial, so the label on the case can match it | Not built |
