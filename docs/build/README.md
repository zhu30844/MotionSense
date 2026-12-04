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

TODO

---

Written by Claude (Opus 5) from the SDK sources and from testing on a Luckfox
Pico Pro Max. Reviewed by ZIXUAN ZHU.
