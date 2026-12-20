# Running unattended

English | [简体中文](unattended_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `RUN`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## RUN-1: A program that exits is started again

**Definition.** A program that exits is started again.

**Description.** The start script runs one loop for each program and starts
it again two seconds after it exits. Stopping the service ends the loop
first, so nothing comes back during an upgrade.

**Notes.** Written in [supervision.md](../design/supervision.md).

## RUN-2: A stalled recorder resets the board

**Definition.** A recorder that has stopped storing frames, for whatever
reason, resets the board within about 45 seconds.

**Description.** The recorder feeds the hardware watchdog only while frames
are being stored, so a hung process, a stalled capture and a blocked card
all end the same way. A clean stop disarms it.

**Notes.** Written in [supervision.md](../design/supervision.md),
[decisions.md](../roadmap/decisions.md#looked-at-and-left-as-it-is). The
watchdog stays armed while the recorder is torn down, so a recorder that
crashes on its way out resets the board too. It was looked at and left as it
is: [issue 100](https://github.com/zhu30844/MotionSense/issues/100).

## RUN-3: Only recording resets the board

**Definition.** Only recording may reset the board: a hung page, a failed
part and a lost network never do.

**Description.** The agent never touches the watchdog. The board is never
reset to get the network back, also when every interface is down: recording
goes on, and a reset would lose a piece of it.

**Notes.** Written in [supervision.md](../design/supervision.md),
[decisions.md](../roadmap/decisions.md#decided),
[modules.md](../design/modules.md#two-kinds-of-failure).

## RUN-4: A board that keeps failing stays reachable

**Definition.** A board whose recorder keeps failing stops trying and stays
reachable, so that it can be looked at and updated.

**Description.** Five exits in a row, each within a minute of its start,
reboot the board. Every boot is counted, and five minutes of recording set
the count back to zero. A boot that finds the count above five starts the
agent without the recorder, which is safe mode. The next power cycle tries
again.

**Notes.** Written in [supervision.md](../design/supervision.md).

## RUN-5: Recorder and web interface fail apart

**Definition.** The recorder and the web interface fail apart: either can
stop or be restarted without the other.

**Description.** They are two programs joined by one socket, which carries
the live picture and nothing else. Recording does not go through it.

**Notes.** Written in [README](../../README.md#how-it-fits-together),
[device-layout.md](../design/device-layout.md#starting-up).

## RUN-6: A missing part does not stop the rest

**Definition.** A part the board lacks, or one that has failed, does not
stop the rest, and its state can be seen.

**Description.** The agent keeps one state for each part: absent, starting,
running, failed or given up. A failed sensor is looked for again once a
minute, and given up after five tries. Every part is compiled in, and the
user cannot switch one off.

**Notes.** Written in [modules.md](../design/modules.md),
[milestones.md](../roadmap/milestones.md#the-baseboard). Not built. What is
not settled is listed in [modules.md](../design/modules.md#not-settled).

## RUN-7: The safe-stop button

**Definition.** Pressing the safe-stop button on the baseboard stops the
recorder cleanly.

**Description.** None yet.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#decided),
[milestones.md](../roadmap/milestones.md#the-baseboard). Not designed: today
the start script starts a recorder that has exited again, as RUN-1 has it.
