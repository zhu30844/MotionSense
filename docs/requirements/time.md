# Time

English | [简体中文](time_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `TIME`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## TIME-1: Local time

**Definition.** Times are shown and recorded in the local zone, daylight
saving included, from a zone the image carries.

**Description.** The image has no zone database. It carries one zone as a
POSIX string, which both programs read.

**Notes.** Written in [timezone.md](../design/timezone.md). Tried with two
zones that have a rule for daylight saving. No board has been run in such a
zone. A zone whose name is in angle brackets is not read by the agent.

## TIME-2: The time is set from a computer

**Definition.** The time can be set from a computer.

**Description.** `./ms time` sets the system's time and writes it to the
clock.

**Notes.** Written in [timezone.md](../design/timezone.md),
[clocks.md](../design/clocks.md). It needs adb. Nothing corrects the time
afterwards: the image has no ntpd.

## TIME-3: The time is kept without a network

**Definition.** A board keeps the time without a network: the better clock
is believed, and a board with no clock to believe starts no earlier than a
date the image carries.

**Description.** At boot the first of these that holds sets the time: the
baseboard's DS3231, when it answers and its time is valid; the SoC's own
clock, when what it holds is not before the floor; the floor, a date the
image carries. A script chooses, not the kernel, since one image runs with
and without a baseboard. A time set from outside is written to both clocks.

**Notes.** Written in [clocks.md](../design/clocks.md),
[issue 109](https://github.com/zhu30844/MotionSense/issues/109),
[milestones.md](../roadmap/milestones.md#the-baseboard). Not built. The
SoC's clock was measured to drift about two minutes a week.

## TIME-4: The time is set without a computer

**Definition.** The time can be set by someone with no computer and no
network.

**Description.** None yet.

**Notes.** Written in
[clocks.md](../design/clocks.md#setting-it-the-first-time). Wanted and not
designed. The simplest way thought of is the browser's time, sent when a
page is opened.
