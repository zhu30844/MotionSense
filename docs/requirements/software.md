# Software requirements

English | [简体中文](software_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

What the image on the board must do for whoever uses it. This is a first
collection, made on 2026-12-20 from what the other documents already said:
the [README](../../README.md), the [roadmap](../roadmap/README.md), the
notes in [`design/`](../design/README.md) and [api.md](../web/api.md).
Nothing was added that was not written somewhere, and nothing was tried on a
board for it. A requirement the owner has in mind and nobody wrote down is
not here yet, and the owner has not gone through the list.

## Who it is for

Someone who wants to know what happened in a place that is still for hours
and moves for seconds: a shared fridge, a store cupboard, a basement. They
flash a board, put in a card and leave it. Later they open a page from a
computer or a phone on the same network, or on a USB cable, and go through a
day quickly. They are not expected to configure anything, and the board is
not watched while it runs.

## How to read the tables

A number is never used again, also after its requirement is dropped. A new
requirement takes the next number of its group.

| State | Meaning |
|---|---|
| built | The documents say it is built on `main` |
| for 2.0 | An open item of the [2.0 milestone](../roadmap/milestones.md#20-milestone) |
| after 2.0 | Listed [after 2.0](../roadmap/milestones.md#after-20) |
| agreed | Decided and not built, with no milestone |
| open | Wanted, and not decided |
| being reworked | Part of the web interface, which is being redone for 2.0. What `main` has may be the old form, the new one or both, and none of it is promised to work until 2.0 is released |

The state follows [milestones.md](../roadmap/milestones.md): when an item is
ticked there, its row here changes in the same pull request.

## Recording

| No. | Requirement | State | Written in |
|---|---|---|---|
| REC-1 | A flashed board with a card and a camera records from power-up, with nothing to install and nothing to configure | built | [README](../../README.md#usage) |
| REC-2 | A day is one continuous recording. Nothing between two moments of activity is left out | built | [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#the-problem) |
| REC-3 | While the scene is still it is recorded at a low rate, 1 frame a second as shipped, and plays back sped up. While something moves it is recorded at the full rate, about 30 frames a second, and plays in real time | built | [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#timeline-model) |
| REC-4 | An action is recorded whole at the full rate: the rate goes back only when nothing has moved for the merge gap, 5 s unless changed. Today it goes back on the first still frame | for 2.0 | [events.md](../design/events.md#an-event), [issue 78](https://github.com/zhu30844/MotionSense/issues/78) |
| REC-5 | The date and time are burned into the picture, recorded and live | built | [README](../../README.md#features) |
| REC-6 | Each stretch of activity is stored as an event: an interval with a kind, when it began and ended, and where it is in the recording. Today a mark is stored about once a second, with no time of day | for 2.0 | [events.md](../design/events.md#what-is-stored) |
| REC-7 | A power loss costs no more than the segment being written | built | [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#segments-and-the-gop) |
| REC-8 | An event that was open when power was lost gets its end at the next start, from the point recording reached | for 2.0 | [events.md](../design/events.md#interruptions) |
| REC-9 | Recording does not stop when the storage fills: below a set amount of free space, 2 GB as shipped, the oldest day is deleted | built | [README](../../README.md#requirements) |
| REC-10 | With no storage mounted nothing is written anywhere, and recording starts when the storage appears | built | [board-file.md](../design/board-file.md), [device-layout.md](../design/device-layout.md#starting-up) |
| REC-11 | What the user may change about recording, detection, the timestamp and cleanup is in one file. A board without the file records with the defaults | built | [configuration.md](../design/configuration.md) |
| REC-12 | A change of light alone does not switch the recording to the full rate | after 2.0 | [milestones.md](../roadmap/milestones.md#features) |
| REC-13 | A person in the picture is detected, on the NPU | after 2.0 | [milestones.md](../roadmap/milestones.md#features) |

## The web interface

What a browser gets from the board, in two groups: the front end is the
pages, and the back end is what the agent serves them. The rules a route or
a field follows are in [api.md](../web/api.md). Both are being redone for
2.0, so every row here is marked as being reworked; where a thing does not
exist yet, its row says so.

### The front end

| No. | Requirement | State | Written in |
|---|---|---|---|
| FE-1 | A page plays the live picture in real time | being reworked | [milestones.md](../roadmap/milestones.md#front-end) |
| FE-2 | A calendar shows which days have footage, and how much activity each had | being reworked | [README](../../README.md#screenshots) |
| FE-3 | A day plays as one recording, with every stretch of activity marked on the seek bar | being reworked | [README](../../README.md#what-it-is-for) |
| FE-4 | A page shows the board's state | being reworked | [README](../../README.md#features) |
| FE-5 | The pages are one application on Vue and Vite, with every function the hand-written pages have | being reworked | [milestones.md](../roadmap/milestones.md#front-end) |
| FE-6 | A page shows the log, and with it safe mode and the count of bad boots. There is none yet | being reworked | [milestones.md](../roadmap/milestones.md#front-end) |
| FE-7 | A page from which an update package is sent. There is none yet | being reworked | [milestones.md](../roadmap/milestones.md#updates) |
| FE-8 | A page on which the user changes the settings. There is none yet, and it is not decided | being reworked | [milestones.md](../roadmap/milestones.md#boards) |
| FE-9 | The pan-tilt head is operated from the live page. Not built: it needs the baseboard's two servos | being reworked | [decisions.md](../roadmap/decisions.md#decided) |
| FE-10 | The recorded temperature and humidity are shown, on the playback timeline. Not built | being reworked | [decisions.md](../roadmap/decisions.md#decided), [milestones.md](../roadmap/milestones.md#the-baseboard) |

### The back end

| No. | Requirement | State | Written in |
|---|---|---|---|
| BE-1 | The live picture is served to up to four viewers at once | being reworked | [api.md](../web/api.md#endpoints) |
| BE-2 | The board reports its own state: version, uptime, memory, processor use, temperature and the last day with footage | being reworked | [api.md](../web/api.md#fields) |
| BE-3 | The board says which days have footage, and for one day its segments and where the activity is | being reworked | [api.md](../web/api.md#routes) |
| BE-4 | Pages, endpoints and recordings are three kinds of address that cannot collide | being reworked | [api.md](../web/api.md#three-namespaces) |
| BE-5 | Every endpoint follows the rules of [api.md](../web/api.md#fields) for its fields. Three still break them | being reworked | [milestones.md](../roadmap/milestones.md#front-end) |
| BE-6 | The settings are read and replaced through an endpoint. There is none yet | being reworked | [api.md](../web/api.md#endpoints) |
| BE-7 | The pan-tilt head is moved through an endpoint, which is what FE-9 calls. There is none yet: it needs the baseboard's two servos | being reworked | [decisions.md](../roadmap/decisions.md#decided) |
| BE-8 | A request passes an authentication middleware before it reaches a route. There is none yet. UPD-6 and ACC-1 rest on it | being reworked | [decisions.md](../roadmap/decisions.md#decided) |
| BE-9 | Temperature and humidity are recorded: read from the baseboard's sensor by the agent, stored on the card, and offered to the pages. Not built | being reworked | [decisions.md](../roadmap/decisions.md#decided), [milestones.md](../roadmap/milestones.md#the-baseboard) |

## Storage

| No. | Requirement | State | Written in |
|---|---|---|---|
| STO-1 | Recordings, configuration and logs go to removable storage whose place the image states, so an SD card and a USB drive are the same to the programs | built | [board-file.md](../design/board-file.md) |
| STO-2 | An ext4 card without the `orphan_file` feature is enough: the board asks for no other preparation | built | [sd-card.md](../design/sd-card.md) |
| STO-3 | A recording tree of another version is set aside whole. It is not converted, and cleanup never deletes it; the status page says how much room it holds and offers to format the card | for 2.0 | [events.md](../design/events.md#versions) |
| STO-4 | The card holds recordings and nothing secret. Settings and secrets are kept on the board. Today the settings are on the card | for 2.0 | [events.md](../design/events.md#where-things-live) |
| STO-5 | Holding a button on a running board erases the settings and secrets, which is also the answer to a forgotten password | for 2.0 | [events.md](../design/events.md#where-things-live) |
| STO-6 | The footage on the card plays on a computer without the board | built | [events.md](../design/events.md#where-things-live) |

## Running unattended

| No. | Requirement | State | Written in |
|---|---|---|---|
| RUN-1 | A program that exits is started again | built | [supervision.md](../design/supervision.md) |
| RUN-2 | A recorder that has stopped storing frames, for whatever reason, resets the board within about 45 seconds | built | [supervision.md](../design/supervision.md) |
| RUN-3 | Only recording may reset the board. A hung page, a failed part and a lost network never do | built | [supervision.md](../design/supervision.md), [decisions.md](../roadmap/decisions.md#decided) |
| RUN-4 | A board whose recorder keeps failing stops trying and stays reachable, so that it can be looked at and updated | built | [supervision.md](../design/supervision.md) |
| RUN-5 | The recorder and the web interface fail apart: either can stop or be restarted without the other | built | [README](../../README.md#how-it-fits-together) |
| RUN-6 | A part the board lacks, or one that has failed, does not stop the rest, and its state can be seen | for 2.0 | [modules.md](../design/modules.md), [milestones.md](../roadmap/milestones.md#the-baseboard) |
| RUN-7 | Pressing the safe-stop button on the baseboard stops the recorder cleanly | for 2.0 | [decisions.md](../roadmap/decisions.md#decided), [milestones.md](../roadmap/milestones.md#the-baseboard) |

## Time

| No. | Requirement | State | Written in |
|---|---|---|---|
| TIME-1 | Times are shown and recorded in the local zone, daylight saving included, from a zone the image carries | built | [timezone.md](../design/timezone.md) |
| TIME-2 | The time can be set from a computer | built | [timezone.md](../design/timezone.md) |
| TIME-3 | A board keeps the time without a network. With two clocks the better one is believed, and a board with no clock to believe starts no earlier than a date the image carries | for 2.0 | [clocks.md](../design/clocks.md), [issue 109](https://github.com/zhu30844/MotionSense/issues/109) |
| TIME-4 | The time can be set by someone with no computer and no network, such as from the browser that opens a page | open | [clocks.md](../design/clocks.md#setting-it-the-first-time) |

## Network

| No. | Requirement | State | Written in |
|---|---|---|---|
| NET-1 | On Ethernet the board takes its address from the network's DHCP server | built | [README](../../README.md#usage) |
| NET-2 | On a USB cable to a computer or a phone the board is a network card with a fixed address, and hands the other end its address. The other end's own way to the internet is left alone. Tried with Linux, and with Android by hand; not tried with macOS and Windows | built | [usb-network.md](../design/usb-network.md) |
| NET-3 | The board's hardware addresses, on Ethernet and on USB, are the same at every boot and after the image is flashed again | built | [ethernet-address.md](../design/ethernet-address.md), [usb-network.md](../design/usb-network.md) |
| NET-4 | When no DHCP server answers on Ethernet the board takes a fixed address, so a computer wired straight to it and set by hand reaches it | agreed | [modules.md](../design/modules.md#the-fallback-address-on-ethernet) |
| NET-5 | The board is reached over Wi-Fi, as a client or as an access point. The provisional plan is a button that opens an access point through which only the camera can be reached | after 2.0 | [milestones.md](../roadmap/milestones.md#the-network-button-a-provisional-plan) |
| NET-6 | The board's host name ends in four characters of the chip's serial, so that the label on the case can match it | open | [decisions.md](../roadmap/decisions.md#open) |

## Updates

| No. | Requirement | State | Written in |
|---|---|---|---|
| UPD-1 | A running board is updated by sending it one package over HTTP | built | [updates.md](../design/updates.md) |
| UPD-2 | A power loss at any point of an update leaves a board that boots and finishes the update | built | [updates.md](../design/updates.md) |
| UPD-3 | A package for another board, one that is damaged and one that carries a part that must not be written are refused before anything is erased | built | [updates.md](../design/updates.md) |
| UPD-4 | The board says which version it runs, so that it can be seen whether an update took | built | [milestones.md](../roadmap/milestones.md#updates) |
| UPD-5 | The partition table that updating needs is in place before 2.0 ships, so that no later version asks for a reflash on its account | built | [partitions.md](../design/partitions.md) |
| UPD-6 | Nobody updates the board without logging in | for 2.0 | [milestones.md](../roadmap/milestones.md#updates) |

## Who may get in

| No. | Requirement | State | Written in |
|---|---|---|---|
| ACC-1 | A login keeps out people on the network. It is not meant to keep out people who can touch the board | after 2.0 | [events.md](../design/events.md#where-things-live), [milestones.md](../roadmap/milestones.md#features) |

Until then anyone who can reach the board can watch, and can flash it. The
[README](../../README.md#scope) says so, and says to use it only on a
network one controls.

## What it runs on

| No. | Requirement | State | Written in |
|---|---|---|---|
| PLAT-1 | The Luckfox Pico Pro Max: RV1106, 256 MB of SPI NAND | built | [README](../../README.md#requirements) |
| PLAT-2 | One image runs on a core board with a baseboard and on one without. Nothing on the baseboard is used yet | built | [clocks.md](../design/clocks.md#it-is-chosen-in-user-space) |
| PLAT-3 | What a board has is stated by a file in the image. The programs are the same on every board | built | [board-file.md](../design/board-file.md) |
| PLAT-4 | Everything on the baseboard is used: the two servos of the pan-tilt head, the OLED, the temperature and humidity sensor, the clock, the chip with the hardware address, the second card slot, the safe-stop button, the lights and the input voltage. The network button is NET-5 | for 2.0 | [milestones.md](../roadmap/milestones.md#the-baseboard), [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md) |
| PLAT-5 | The Luckfox Pico Ultra, as a product of its own, with audio | after 2.0 | [milestones.md](../roadmap/milestones.md#luckfox-pico-ultra) |
| PLAT-7 | A 4-inch screen, a microphone and a speaker | after 2.0 | [milestones.md](../roadmap/milestones.md#features) |

## Working on it

| No. | Requirement | State | Written in |
|---|---|---|---|
| DEV-1 | The pages can be worked on without a board: the real recorder and the real agent run on a computer and produce data in the board's format | built | [milestones.md](../roadmap/milestones.md#development) |
| DEV-2 | The image builds on an x86-64 Linux computer, in the container the SDK fork carries | built | [README](../../README.md#building) |

## Not required

Left out on purpose. Each was decided, and a new reason is needed to open it
again.

| What | Written in |
|---|---|
| A security product. Nothing here has had a security review | [README](../../README.md#scope) |
| RTSP, and anything that needs it | [decisions.md](../roadmap/decisions.md#decided) |
| Finding the board by name on the USB network, and old versions of Windows there | [decisions.md](../roadmap/decisions.md#decided) |
| Switching a module off by the user | [decisions.md](../roadmap/decisions.md#decided) |
| Keeping recordings or configuration from 1.x: 2.0 starts from a reflash and an empty card | [milestones.md](../roadmap/milestones.md#20-milestone) |
| Going back to the version before an update | [updates.md](../design/updates.md) |
| A list of events, and thumbnails | [events.md](../design/events.md#not-in-this-design) |
| An encrypted card | [events.md](../design/events.md#where-things-live) |
| Resetting the board to get the network back | [decisions.md](../roadmap/decisions.md#decided) |
| Audio on the Pro Max | [decisions.md](../roadmap/decisions.md#decided) |
