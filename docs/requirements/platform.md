# What it runs on

English | [简体中文](platform_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `PLAT`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## PLAT-1: The Pro Max

**Definition.** The image runs on the Luckfox Pico Pro Max: RV1106, 256 MB
of SPI NAND.

**Description.** None yet.

**Notes.** Written in [README](../../README.md#requirements),
[partitions.md](../design/partitions.md).

## PLAT-2: One image, with and without a baseboard

**Definition.** One image runs on a core board with a baseboard and on one
without.

**Description.** None yet.

**Notes.** Written in
[clocks.md](../design/clocks.md#it-is-chosen-in-user-space),
[modules.md](../design/modules.md#not-settled). How the image knows whether
the baseboard's parts are to be expected is not settled.

## PLAT-3: The board file

**Definition.** What a board has is stated by a file in the image; the
programs are the same on every board.

**Description.** The file is `/etc/motionsense/board.json`, and it is
read-only. It is apart from the user's configuration: one says what is
there, the other what the user wants.

**Notes.** Written in [board-file.md](../design/board-file.md),
[milestones.md](../roadmap/milestones.md#boards).

## PLAT-4: Everything on the baseboard is used

**Definition.** Everything on the baseboard is used.

**Description.** That is the two servos of the pan-tilt head, the OLED, the
temperature and humidity sensor, the clock, the chip with the hardware
address, the second card slot, the safe-stop button, the lights and the
input voltage.

**Notes.** Written in
[milestones.md](../roadmap/milestones.md#the-baseboard),
[DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md),
[decisions.md](../roadmap/decisions.md#decided). The agent drives none of it
yet. Some parts have requirements of their own: the servos FE-9 and BE-7,
the sensor FE-10 and BE-9, the clock TIME-3, the safe-stop button RUN-7. The
network button is NET-5.

## PLAT-5: The Pico Ultra

**Definition.** The Luckfox Pico Ultra is supported, as a product of its
own, with audio.

**Description.** None yet.

**Notes.** Written in
[milestones.md](../roadmap/milestones.md#luckfox-pico-ultra),
[decisions.md](../roadmap/decisions.md#decided). It gets no baseboard.

## PLAT-7: A screen, a microphone and a speaker

**Definition.** A 4-inch screen, a microphone and a speaker are supported.

**Description.** The screen is a process of its own, woken by motion. The
speaker is for prompt and greeting sounds, and for an alarm.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#features).
None of the three is on the baseboard.
