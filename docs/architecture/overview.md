# Overview

English | [简体中文](overview_cn.md)

[docs](../README.md) / [architecture](README.md)

Last edited: 2026-12-20

The parts of a running board and how they are joined. It was put together on
2026-12-20 from the notes in [`design/`](../design/README.md) and from the
source tree as it is on `main`; nothing was tried on a board for it. Each
part is described only as far as the others need to know it. The note named
beside a part has the rest.

## Around the board

| What | How it meets the board |
|---|---|
| The camera | Through the SoC's ISP. Only the recorder reads it |
| The storage | An SD card, mounted where the [board file](../design/board-file.md) says. It holds the recordings, the configuration and the logs |
| A browser | HTTP for pages and data, WebRTC for the live picture, over Ethernet or the USB network |
| A computer with adb | Over USB. It is how the board is debugged, and how `./ms` reaches it |
| An update package | Sent over HTTP, kept in flash until it is written |
| The baseboard | What 2.0 runs on: the pan-tilt head with its two servos, the OLED, the sensor, the clock and the rest. The same image runs with and without it. The agent drives none of its parts yet |

## The parts

```
   camera                                   browser
     |                                         |
     v                                  HTTP and WebRTC
+--------------------+   live H264   +--------------------+
|    MotionSense     | ------------> | motionsense-agent  |
|  the recorder, C   |  unix socket  |  the agent, Go     |
+--------------------+               +--------------------+
     | writes                 reads |          | stores
     v                              v          v
+-----------------------------------------+  +-------------------+
| storage: DCIM/ and MotionSense/         |  | /userdata/update/ |
+-----------------------------------------+  +-------------------+
                                                       |
     started and watched by S99motionsense         ms-update,
                                                  then recovery
```

| Part | In the sources | What it owns | Note |
|---|---|---|---|
| The recorder, `MotionSense` | `src/`, `include/` | The camera, detection, encoding, the timestamp in the picture, the segments and the databases on storage, cleanup, the watchdog | [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md), [events.md](../design/events.md) |
| The agent, `motionsense-agent` | `agent/` | The network side: the pages, the endpoints, the live picture to browsers, taking an update package in | [api.md](../web/api.md) |
| The pages | `agent/static/`, hand-written; `agent/web/`, on Vue, served under `/v2/` | What the user sees. They are files inside the agent's binary | [api.md](../web/api.md#pages) |
| The start scripts | `onboard/` | Bringing the board up: the camera's kernel modules and the Ethernet address in `RkLunch.sh`, the USB network in `S50usbdevice`, the two programs in `S99motionsense` | [device-layout.md](../design/device-layout.md), [supervision.md](../design/supervision.md) |
| The updater | `onboard/update/` | Checking a package and writing it: `ms-update` in the running system, `recovery.sh` in the recovery system | [updates.md](../design/updates.md) |
| The image | The board configuration in the SDK fork | The partition table, the kernel and its device tree, the root file system and what is left out of it | [partitions.md](../design/partitions.md), [board-configuration.md](../build/board-configuration.md) |
| On the computer | `ms`, `scripts/`, `vendor/pcsim` | Day-to-day commands, packaging, and the simulator that runs the recorder and the agent without a board | [the manual](../manual/README.md) |

## What passes between them

| Between | What | Rule |
|---|---|---|
| Recorder and agent | The live picture, as H264 frames over the unix socket `/tmp/motionsense-stream.sock`. The recorder creates it and the agent dials it | Recording does not go through it. A broken socket costs the live view and nothing else |
| Recorder and agent | The recordings and their databases on storage | The recorder is the only writer. The agent opens them to read |
| Recorder and user | `config.json` on storage | Written once by the recorder with the defaults, read once at start, never overwritten |
| Image and both programs | `/etc/motionsense/board.json` | Read-only. It says what the board has; `config.json` says what the user wants |
| Agent and updater | The package in `/userdata/update/`, then the result and the log there | The agent stores the package and runs `ms-update`. It removes nothing |
| Updater and boot loader | A mark in `misc` | Set last by `ms-update`, cleared last by recovery, so a power loss starts the flash over |
| Start script and recorder | The exit status, and the count of bad boots in `/userdata/motionsense/` | Five quick exits reboot the board; too many bad boots start the agent alone |
| Recorder and SoC | `/dev/watchdog` | Fed only while frames are being stored |
| Agent and browser | The routes of [api.md](../web/api.md) | Three namespaces: `/api/`, `/media/`, and pages |

## Inside the recorder

The camera's picture leaves the ISP on three paths, and each has a thread of
its own.

| Thread | Does |
|---|---|
| record | Takes the full-size frames, keeps the ones the current rate asks for, rewrites their time, has them encoded and queues the result for the writer |
| writer | The only one that touches storage: cuts the encoded stream into segments, writes the playlists and the databases, starts a new directory at a new day, deletes the oldest day when room runs low |
| detection | Reads the motion detector on a small copy of the picture and sets the state the record thread follows |
| live | Takes the second encoder's frames and pushes them into the socket |
| timestamp | Redraws the date and time that are burned into both pictures |

The main thread feeds the watchdog, and only while the count of stored
frames goes up.

## Inside the agent

| Package under `agent/internal/` | Does |
|---|---|
| `server` | The routes: status, recordings, media files, update |
| `stream` | Reads the frames from the socket and sends them to browsers over WebRTC, on one shared track |
| `recording` | Knows the layout of the recordings on storage, and refuses a path that would leave it |
| `database` | Reads the recorder's databases |
| `board` | Reads the board file |
| `peripheral` | Code for the OLED and the servo. No other package uses it yet |

## Rules that hold across the parts

- **One writer.** The recorder alone writes the recordings and their
  databases. Everything else reads.
- **The agent never deletes a file**, and never truncates one it did not
  write. What has to go is removed by a script on the board or by the
  recorder.
- **The agent never touches the vendor's media stack**, and is built without
  cgo: one static binary.
- **The two programs fail apart.** Either can exit and be started again
  without the other noticing more than the live view.
- **The watchdog belongs to recording.** Nothing else resets the board: not
  a hung page, not a failed part, not a lost network.
- **What the board has and what the user wants are two files.** The first is
  the image's and read-only, the second is the user's.
- **The programs are the same on every board.** What differs between boards
  is in the image.
- **The vendor's files stay as they are** unless a switch cannot be declared
  in ours. The ones that had to change are listed in
  [upstream-deltas.md](../build/upstream-deltas.md).
- **The card is neither secret nor trusted.** Agreed in
  [events.md](../design/events.md#where-things-live) and not yet true: the
  settings are still on it.

## Which part answers which requirement

The numbers are those of
[software.md](../requirements/software.md).

| Requirements | Answered by |
|---|---|
| REC-1 | The image and the start scripts: both programs are in it and started at boot |
| REC-2 to REC-8 | The recorder: the record, detection and writer threads |
| REC-9, REC-10 | The recorder's writer, with the board file for where storage is |
| REC-11 | The recorder, reading `config.json` |
| FE-1 to FE-8 | The pages: `agent/static/`, and `agent/web/` which replaces it |
| FE-9, BE-7 | The live page, an endpoint in the agent, and the servo code under `peripheral`. Not built |
| BE-1 | The recorder's live thread, the socket, and `stream` in the agent |
| BE-2 to BE-6 | `server` and `database` in the agent |
| BE-8 | `server` in the agent, in front of its routes. Not built |
| FE-10, BE-9 | The pages, `server`, and the agent's module for the sensor. Not built |
| STO-1, STO-2 | The board file, and the kernel's device tree for the card slot |
| STO-3 to STO-5 | The recorder for the tree, the agent for the settings, recovery for the reset. Not built |
| STO-6 | The layout the writer leaves on the card |
| RUN-1 to RUN-4 | `S99motionsense` and the recorder's watchdog |
| RUN-5 | The split into two programs, and the socket as their only live link |
| RUN-6 | Modules in the agent. Not built |
| RUN-7 | A button on the baseboard, the start script and the recorder. Not built |
| TIME-1, TIME-2 | The image's zone file, read by both programs; `./ms time` |
| TIME-3 | A script early in boot, and the kernel's configuration. Not built |
| NET-1 to NET-4 | The start scripts and the system's own programs. The agent repairs no interface |
| UPD-1 to UPD-5 | The agent's update route, the updater, and the partition table |
| UPD-6, ACC-1 | The agent and the pages. Not built |
| PLAT-1 to PLAT-3 | The image and the board file |
| DEV-1 | `vendor/pcsim` and `scripts/pcsim.sh` |

## What is to change

| What | When | Note |
|---|---|---|
| The databases hold events as intervals, and the frame rate and the event become one decision | 2.0 | [events.md](../design/events.md) |
| Settings and secrets move from the card to `/userdata`, and the agent becomes their writer | 2.0 | [events.md](../design/events.md#where-things-live) |
| The Vue pages replace the hand-written ones and leave `/v2/` | 2.0 | [milestones.md](../roadmap/milestones.md#front-end) |
| The agent drives the baseboard's parts and keeps a state for each part the board may lack | 2.0 | [modules.md](../design/modules.md), [milestones.md](../roadmap/milestones.md#the-baseboard) |
| A script chooses the clock at boot | 2.0 | [clocks.md](../design/clocks.md) |
