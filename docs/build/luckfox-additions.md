# What Luckfox added on top of the Rockchip SDK

English | [简体中文](luckfox-additions_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-05

The hook and overlay machinery is Rockchip's; the scripts filling it are
Luckfox's, and they all live in `project/cfg/BoardConfig_IPC/`.

| Script | Hook | Used by |
|---|---|---|
| `luckfox-buildroot-oem-pre.sh` | `RK_PRE_BUILD_OEM_SCRIPT` | 11 board configs |
| `luckfox-buildroot-nocsi-oem-pre.sh` | same | 2 (boards with no camera) |
| `luckfox-glibc-oem-pre.sh` | same | none currently |
| `luckfox-userdata-pre.sh` | `RK_PRE_BUILD_USERDATA_SCRIPT` | 14 board configs |
| `luckfox-rv1106-tb-spi_nand-post.sh` | `RK_POST_BUILD_SCRIPT` | the SPI NAND fastboot config |
| `luckfox-rv1106-tb-emmc-post.sh` | same | the eMMC fastboot config |
| `luckfox-systemd-off-modem-post.sh` | same | none currently |

The `*-oem-pre.sh` scripts are all the same shape: an `lf_rm` helper and a
`remove_data()` that deletes from `$RK_PROJECT_PACKAGE_OEM_DIR` — the AIISP
models, `libdrm`, `libkms`, `libfreetype`, `libiconv`, `librkAVS`, `libjpeg`,
`libpng`, and the vqe data files. `motionsense-oem-pre.sh` is that file plus
this board's own removals.

`luckfox-userdata-pre.sh` deletes `*.sh` and `*.bmp` from the userdata staging.

The fastboot `*-post.sh` scripts are larger: they prune `usr/ko` down to the
modules a fast boot needs and strip the oem tree to a keep-list.

Overlays, same directory under `overlay/`:

| Overlay | Installs |
|---|---|
| `overlay-luckfox-config` | `usr/bin/luckfox-config` and two init scripts, `S99luckfoxconfigload` (runs `luckfox-config load` at boot) and `S99luckfoxcustomoverlay` |
| `overlay-luckfox-buildroot-init` | `S50sshd`, `S60micinit`, `S99hciinit`, `S99python`, `S99rtcinit`, `S99usb0config`, `etc/profile`, `usr/bin/iomux` |
| `overlay-luckfox-buildroot-shadow` | `etc/shadow`, `etc/ssh/sshd_config`, `etc/samba/{smb.conf,smbpasswd}` |
| `overlay-luckfox-wifibt-firmware` | rtl8723b firmware blobs |
| `overlay-luckfox-fastboot`, `-buildroot-tiny` | trimmed `etc/inittab`, `etc/fstab` for fast boot |
| `-buildroot-86panel`, `-rgb`, `-webbee`, `-sim7600g`, `-ppp`, `-glibc-*` | other Luckfox boards |

The Pro Max image takes none of them. `luckfox-config` re-muxes header pins at
boot, and the baseboard's pins are fixed in the device tree. Of the rest, most
did nothing in this image (no Python, `amixer`, `hciattach` or samba to act
on), and `S99rtcinit` would write 2024-01-01 into an RTC it found unset. What
was still needed is now MotionSense's own, installed by its `Makefile`:

| Was | Now |
|---|---|
| `S99usb0config` giving `usb0` `172.32.0.93` and bringing the gadget back after a replug | our own `S50usbdevice`, and `ms-net` |
| `chown` of `/var/empty` in `S50sshd` | not needed once the image's files are root's; `S50sshd` is buildroot's |
| `etc/ssh/sshd_config` with `PermitRootLogin yes` | `sshd_config` in this repository |
| `etc/shadow` with root's password | `BR2_TARGET_GENERIC_ROOT_PASSWD` in `buildroot-packages.fragment` |
| `etc/profile` | buildroot's |

The staging directory `output/out/rootfs_uclibc_rv1106` is not cleared by
`./build.sh firmware`, so a file from an overlay that has been dropped stays in
the image until `./build.sh rootfs` unpacks the directory afresh.

Luckfox also added to `build.sh` itself: the `LF_*` board-config variables
(`LF_TARGET_ROOTFS`, `LF_BOOT_MEDIA`, `LF_HARDWARE`, `LF_SYSTEM`,
`LF_ORIGIN_BOARD_CONFIG`, `LF_WIFI_SSID`/`LF_WIFI_PSK`,
`LF_ENABLE_SPI_NAND_FAST_BOOT`), the `lunch` menu built from those arrays, and
`lf_blkenvpackage`, which packs `sd_update.img` for SD-card boot mediums.

`Makefile` here is a thin wrapper. It includes `../Makefile.param` for the
cross toolchain and media paths, then drives the same CMake build the
standalone flow uses. Two details that bite if you copy it elsewhere:

- `CURRENT_DIR` must be evaluated *before* `include ../Makefile.param`, which
  pulls in `.BoardConfig.mk` and would otherwise be what
  `$(lastword $(MAKEFILE_LIST))` points at.
- `SHELL := /bin/bash` is required. `Makefile.param`'s copy and strip macros
  use `[[ ]]`, and GNU make does not pass `SHELL` down to sub-makes.
