# How MotionSense is built

Last edited: 2026-12-05

MotionSense targets the Luckfox Pico Pro Max (Rockchip RV1106, SPI NAND).
It is built as an application inside the Luckfox SDK, and lives at
`project/app/motionsense` in a fork of that SDK:

- SDK fork: <https://github.com/zhu30844/luckfox-pico-sdk>
- This repo is a submodule of it.

Two things get built: `MotionSense`, the C daemon, and `motionsense-agent`,
the Go HTTP UI/API under `agent/`. Both land in `/oem/usr/bin` and are started
by the same init script.

This folder is about how the build works and how the SDK is laid out. What to
type, from building and flashing an image to pushing to a running board and
making a release, is under [`manual/`](../manual/README.md). What the image
is like once it runs, from where things are on the device to partitions and
updates, is under [`design/`](../design/README.md).

## Index

| Document | What it holds |
|---|---|
| [The build chain](build-chain.md) | How `./build.sh` reaches the app, what `build_firmware` does with the result, and who owns the files in the image |
| [What Luckfox added on top of the Rockchip SDK](luckfox-additions.md) | The vendor's hooks, scripts and overlays, and what became of each in this image |
| [Build parallelism](parallelism.md) | Why buildroot builds one package at a time, the setting that changes it, and what was measured |
| [The Go agent](go-agent.md) | The flags the agent is built with, and why each is there |
| [Where dependencies come from](dependencies.md) | Rockchip's libraries, media-server, and the packages asked of buildroot |
| [Board configuration](board-configuration.md) | The product's own directory in the SDK fork, and its device tree |
| [Upstream deltas that cannot be moved](upstream-deltas.md) | The vendor files edited in place, to be merged by hand when syncing with upstream |

---

Written by Claude (Opus 5) from the SDK sources and from testing on a Luckfox
Pico Pro Max. Reviewed by ZIXUAN ZHU.
