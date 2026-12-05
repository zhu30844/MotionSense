# Board configuration

English | [简体中文](board-configuration_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-05

Product-specific configuration lives in its own directory in the SDK fork,
leaving upstream Luckfox files untouched:

```
project/cfg/BoardConfig_MotionSense_Pro_Max/
├── BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk
├── motionsense-oem-pre.sh                    oem trimming for this board only
├── motionsense-rootfs-post.sh                rootfs trimming for this board only
└── overlay/
    └── overlay-motionsense/etc/
        ├── motionsense/board.json
        ├── hostname, hosts, issue            the board's name
        └── TZ

sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts
sysdrv/tools/board/buildroot/motionsense_defconfig
```

The symlinks are load-bearing. `post_overlay()` and the pre-build hooks
resolve names against the board config's own directory, and `post_overlay()`
guards with `[ -d ]`, skipping a missing overlay silently. Without them the
build succeeds while dropping the vendor init scripts from the image.

## Device tree

`rv1106g-motionsense-pro-max.dts` includes the vendor `rv1106-luckfox-pico-pro-max-ipc.dtsi`
and overrides only what differs, so the vendor dts is never edited. Adding a
`.dts` needs no Makefile change: the kernel builds it via `make <name>.img`
through the generic `%.dtb` pattern rule, and none of the vendor luckfox dts
files are registered in `arch/arm/boot/dts/Makefile` either.

It also corrects the vendor dts, where the sdmmc node spells the property
`max-freqency`; that spelling is ignored and the controller inherits
`max-frequency = <200000000>` from `rv1106.dtsi`.
