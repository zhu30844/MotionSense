# MotionSense

English | [简体中文](README_cn.md)

Last edited: 2026-12-20

> **Status.** To use MotionSense, take a
> [v1 release](https://github.com/zhu30844/MotionSense/releases) or the
> [`1.x` branch](https://github.com/zhu30844/MotionSense/tree/1.x). `main` is
> being reworked towards 2.0, and nothing on it is promised to work until 2.0
> is released.

Motion-triggered video recording for the Luckfox Pico Pro Max (Rockchip
RV1106; the Pico Ultra is planned for after 2.0). Records H.264 to HLS on
the SD card, serves a live view over WebRTC and a playback UI over HTTP, and
logs motion events to SQLite.

## What is in this repository

Two things.

**The program**, which the rest of this page is about: what it is for, how to
use it and how it is built.

**What it took to build it on the Luckfox Pico SDK**, written so that someone
with the same chip can use it without the program:

- [docs/blog/](docs/blog/README.md): one problem to a post, with the method,
  the place in the SDK's source, the traps and the checks. Putting an
  application of your own into the SDK's build, changing the partition table,
  updating through recovery, network addresses that stay, CPU frequency
  scaling, a Wi-Fi hotspot.
  The posts are also a site with search: <https://zhu30844.github.io/MotionSense/>.
- [docs/build/](docs/build/README.md): how the SDK's build works, and what
  Luckfox added on top of Rockchip's.
- [docs/devnotes/](docs/devnotes/README.md): bugs by symptom, cause and fix.
- [The SDK fork](https://github.com/zhu30844/luckfox-pico-sdk): the board
  configuration, the device tree and a devcontainer, with this repository in
  it as a submodule.

All of it was done on a Pico Pro Max: RV1106, SPI NAND.

## What it is for

Originally written for a shared fridge — who took what. It may suit other
scenes of the same shape, static for hours with a few seconds of activity: a
dorm room, a store cupboard, a warehouse aisle, a basement.

- **Get through a whole day fast.** Idle stretches play back sped up, with no
  scrubbing back and forth.
- **See the moment at full speed.** Motion is recorded and played at the high
  rate.
- **Save storage.** Idle time is recorded at one frame per second, so a day of
  footage stays small.
- **See where the activity was.** Every switch to the high rate leaves a mark
  on the seek bar.

## Screenshots

Live view, with the OSD timestamp and the device status bar:

![Live view](docs/img/Screenshot%20From%202026-09-05%2012-52-56.png)

History: a calendar of the days with footage, coloured by how much motion each
day had:

![Motion calendar](docs/img/Screenshot%20From%202026-09-05%2012-19-39.png)

Playback of one day. The red marks on the seek bar are the switches to the
high rate:

![Playback](docs/img/Screenshot%20From%202026-09-05%2012-20-03.png)

## Features

- **Adaptive frame rate.** Records at 1 fps while idle and about 30 fps while motion
  is detected. Thresholds, sensitivity and night mode are configurable.
- **HLS recording.** One `.ts` per keyframe by default, organised into
  date-based directories with a per-day event database and automatic cleanup
  when free space runs low.
- **Live view and playback.** Live H.264 over WebRTC, recordings
  browsable by date, plus a `/api/status` endpoint reporting uptime, memory,
  load, SoC temperature and the last day with footage.
- **OSD timestamp** burned into both the recording and the live stream.

## Requirements

- Luckfox Pico Pro Max, SPI NAND boot
- An SD card, **ext4**. It must not carry the `orphan_file` feature — the 5.10
  kernel cannot mount that read-write. See
  [docs/design/sd-card.md](docs/design/sd-card.md).
- Enough card for the footage you want to keep. Below
  `storage.disk_free_min_mb`, 2 GB by default, the oldest day is deleted to
  make room; recording itself never stops.
- x86-64 Linux host

## Usage

1. **Flash the image.** Download the latest image and flash it to the onboard
   SPI NAND with the full one-click flash, not to the SD card. The Luckfox wiki
   covers how: [Getting Started](https://wiki.luckfox.com/Luckfox-Pico-RV1106/Getting-Started/Pico-Pro-Max/).
2. **Format the SD card as ext4.** On Windows, [DiskGenius](https://www.diskgenius.com/)
   can do it; on Linux, use the commands below.

   Check the version first with `mke2fs -V`. On 1.47 or later, run them as
   they are. Below 1.47 (Ubuntu 22.04 ships 1.46.5), drop `-O ^orphan_file`
   from step 4 of the commands, or it fails with `Invalid filesystem option
   set`; older versions never enable the feature anyway.

   ```bash
   # 1. Find the card first; do not pick the wrong disk
   lsblk -o NAME,SIZE,MODEL,MOUNTPOINTS

   # 2. Unmount any mounted partitions on the card
   sudo umount /dev/sdX?*

   # 3. Repartition: MBR, one partition across the whole card
   sudo parted -s /dev/sdX mklabel msdos mkpart primary ext4 1MiB 100%

   # 4. Format as ext4 without orphan_file
   sudo mkfs.ext4 -O ^orphan_file -m 0 -L MOTIONSENSE /dev/sdX1

   # 5. Check: orphan_file must not be in the output
   sudo dumpe2fs -h /dev/sdX1 | grep -i features
   ```

3. **Power up.** Insert the SD card and the camera, connect the network and
   power the board. It starts recording on boot with nothing to configure.
4. **Open the web page.** Browse to `http://<board IP>/` for the live view and
   playback. The address depends on how the board is connected:
   - **Ethernet to a router**: the board gets its address over DHCP. Find it in
     the router's device list, or with `adb shell ifconfig eth0`.
   - **USB to a computer**: the board's USB network interface is fixed at
     `172.32.0.93`, and the board gives the computer an address on the new
     interface that appears there. Open `http://172.32.0.93/`.
   - **Ethernet straight to a computer**: nothing hands out addresses, so both
     ends need one set by hand. See [Offline communication](https://wiki.luckfox.com/Luckfox-Pico-RV1106/Ethernet-Config/#1-offline-communication)
     on the Luckfox wiki.

## How it fits together

Two processes, split by what each language is good at:

- **`MotionSense`**, in C, owns the pipeline — ISP, encoder and IVS motion
  detection through Rockchip's rockit, writing HLS and the metadata databases
  to the card. Nothing sits between it and the hardware.
- **`motionsense-agent`**, in Go, owns the network — HTTP, the UI, the API. It
  never touches rockit, so **no cgo**: a static binary built with
  `CGO_ENABLED=0`, reading the databases through `modernc.org/sqlite` in pure
  Go. It serves on port 80 as root, 3000 otherwise.

They talk over a unix socket (`/tmp/motionsense-stream.sock`), which keeps the
split honest: the daemon can die without taking the web interface with it, and
the agent restarts without disturbing a recording.

Configuration is one `config.json` on the SD card. The daemon writes it with
the defaults on first boot and never overwrites it after that, so a blank card
still records. [docs/design/configuration.md](docs/design/configuration.md)
lists the keys.

`S99motionsense` starts both; the vendor's `rkipc` app is not in the image. Each waits for the card to mount by itself, and is started again if it
exits; a recorder that stops storing frames resets the board through the
hardware watchdog. [docs/design/supervision.md](docs/design/supervision.md)
has the details. The script ships in the
image, so a flashed board records from first boot with nothing to install and
nothing to configure.

## Building

This is an application inside the Luckfox SDK, integrated the Rockchip SDK way
at `project/app/motionsense`. The SDK fork below carries the board
configuration, the device tree and the development environment; clone the
whole SDK:

**<https://github.com/zhu30844/luckfox-pico-sdk>**

The commands, from the clone to the flash, are in
[docs/manual/build-and-flash.md](docs/manual/build-and-flash.md).

### Development container

The devcontainer is in the **SDK fork**, not in this repository — open
`luckfox-pico-sdk` in VS Code, not `MotionSense`. VS Code will offer *Reopen in
Container*; the image carries the cross toolchain, Go, and the build
dependencies, with `LF_SDK`, `LF_TOOLCHAIN` and `LF_SYSROOT` already set.

Editing this app means editing `project/app/motionsense` inside that workspace.
Building on the host works too — `./build.sh` puts the toolchain on `PATH`
itself — provided the SDK's build dependencies are installed.

[docs/manual/](docs/manual/README.md) has what to type: building, flashing,
connecting to a board, pushing to it, releasing.
[docs/build/](docs/build/README.md) covers how the build works and how the SDK
is laid out. [docs/requirements/](docs/requirements/README.md) says what it
must do, and [docs/architecture/](docs/architecture/README.md) how the whole
is divided. [docs/design/](docs/design/README.md) covers what is on the device
once it runs. [docs/devnotes/](docs/devnotes/README.md) has what working on
the board has taught, the bugs that present as something else among it.

## Known issues

Known problems are kept as
[issues](https://github.com/zhu30844/MotionSense/issues). Each says what is
seen, what is known about it and what would settle it.

## Planned

See the [roadmap](docs/roadmap/README.md).

## Contributing

How to report something and how to propose a change is in
[CONTRIBUTING.md](CONTRIBUTING.md).

## Scope

A learning project. Not built, tested or reviewed as a security product, and
not suitable for one.

Concretely, on the image this repository produces:

- The HTTP interface has no authentication. Anyone who can reach port 80 can
  watch the live stream and every recording.
- The root password is the default, `luckfox`.
- Recordings and the metadata databases are unencrypted on the SD card.
- Nothing here has had a security review.

Use it only on a LAN you control. Do not expose it to the internet.

The author accepts no responsibility.

## Licence

The software is under the MIT licence: see [LICENSE](LICENSE).

The hardware designs in `hardware/`, the baseboard and the enclosure, are
Copyright (c) 2026 ZIXUAN ZHU and licensed under the CERN Open Hardware
Licence Version 2 - Permissive: see [hardware/LICENSE](hardware/LICENSE).
They are provided without any warranty, as its section 5 says.

[docs/third-party/components.md](docs/third-party/components.md) says which
paths each of the two covers, and lists everything in the tree that is
covered by neither.

## Acknowledgements

Thanks to my brothers at XMUM who lived in LY8 in 2023-2024: without your
heated discussions this project would not exist.
