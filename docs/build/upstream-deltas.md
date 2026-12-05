# Upstream deltas that cannot be moved

English | [简体中文](upstream-deltas_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-05

Product changes live in the directories listed in
[board-configuration.md](board-configuration.md). Fourteen vendor files
differ from upstream's. From the SDK's root, with upstream fetched, this
lists them, with the two READMEs and `.gitignore`:

```sh
git diff --diff-filter=M --name-only upstream/main...HEAD
```

Nine carry edits that cannot move to those directories, because they are
where build switches are read rather than declared. These need merging by
hand when syncing upstream:

| File | Why |
|---|---|
| `media/luckfox/Makefile` | reads `RK_ENABLE_LUCKFOX_TEST` |
| `media/sysutils/Makefile` | reads `RK_ENABLE_SYSUTILS_TESTS` |
| `media/ive/ive/CMakeLists.txt`, `media/rga/Makefile`, `media/rockit/rockit/mpi/CMakeLists.txt` | read `RK_ENABLE_SAMPLE` and friends |
| `media/cfg/cfg.mk` | `CONFIG_RK_ISP_BUILD_DEMO=n`, a value not a switch |
| `sysdrv/Makefile` | passes `BR2_CCACHE_DIR`; copies `*_defconfig` so a board can ship its own |
| `sysdrv/tools/board/buildroot/luckfox_pico_defconfig` | `BR2_DL_DIR` |
| `project/build.sh` | reads `LF_JOBS`, and `RK_RECOVERY_LUNCH_SCRIPT` for a board's own recovery script |

Three carry a fix of ours to the vendor's own code:

| File | What |
|---|---|
| `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh` | packs with the `mkfs.ubifs` buildroot built, when there is one, so the files in an image are root's |
| `project/cfg/BoardConfig_IPC/BoardConfig-SD_CARD-Buildroot-RV1106_Luckfox_Pico_Pro_Max-IPC.mk`, `project/cfg/BoardConfig_IPC/BoardConfig-SPI_NAND-Busybox-RV1106_Luckfox_Pico_Pro_Max-IPC_FASTBOOT.mk` | `LF_ORIGIN_BOARD_CONFIG` named another board's file |

Two are patches from upstream pull requests, taken unchanged. They stop
being a difference when upstream merges them:

| File | From |
|---|---|
| `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi` | upstream pull request 305: the CPU's supply at one voltage and the rates that go with it; see [the post](../blog/cpu-frequency.md) |
| `sysdrv/source/uboot/u-boot/disk/part_env.c` | upstream pull request 384: partition offsets added up in 64 bits |

Turning a package **off** takes more than listing it. A `# BR2_X is not set`
line appended after the base defconfig is read as a comment and changes
nothing, so `gen-buildroot-defconfig.sh` deletes the enabling line from the
base instead.
