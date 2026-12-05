# 无法迁出的上游改动

[English](upstream-deltas.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-05

产品改动位于 [board-configuration_cn.md](board-configuration_cn.md) 列出的目录中。有十四个 vendor 文件和上游的不一样。在 SDK 根目录下，取过上游之后，下面这条命令会把它们列出来，连同两份 README 和 `.gitignore`：

```sh
git diff --diff-filter=M --name-only upstream/main...HEAD
```

其中九个带有无法迁到那些目录里的修改，因为它们是读取构建开关的地方，而不是声明开关的地方。与上游同步时需要手动合并：

| 文件 | 原因 |
|---|---|
| `media/luckfox/Makefile` | 读取 `RK_ENABLE_LUCKFOX_TEST` |
| `media/sysutils/Makefile` | 读取 `RK_ENABLE_SYSUTILS_TESTS` |
| `media/ive/ive/CMakeLists.txt`、`media/rga/Makefile`、`media/rockit/rockit/mpi/CMakeLists.txt` | 读取 `RK_ENABLE_SAMPLE` 等 |
| `media/cfg/cfg.mk` | `CONFIG_RK_ISP_BUILD_DEMO=n`，是一个值而不是开关 |
| `sysdrv/Makefile` | 传入 `BR2_CCACHE_DIR`；复制 `*_defconfig`，使开发板可以携带自己的 defconfig |
| `sysdrv/tools/board/buildroot/luckfox_pico_defconfig` | `BR2_DL_DIR` |
| `project/build.sh` | 读取 `LF_JOBS`，以及让板子指定自己 recovery 脚本的 `RK_RECOVERY_LUNCH_SCRIPT` |

三个带的是我们对 vendor 自己代码的修正：

| 文件 | 改了什么 |
|---|---|
| `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh` | 有 buildroot 编出来的 `mkfs.ubifs` 时就用它打包，这样镜像里的文件属于 root |
| `project/cfg/BoardConfig_IPC/BoardConfig-SD_CARD-Buildroot-RV1106_Luckfox_Pico_Pro_Max-IPC.mk`、`project/cfg/BoardConfig_IPC/BoardConfig-SPI_NAND-Busybox-RV1106_Luckfox_Pico_Pro_Max-IPC_FASTBOOT.mk` | `LF_ORIGIN_BOARD_CONFIG` 原来写的是另一块板子的文件名 |

两个是从上游的 pull request 原样拿来的补丁。上游合并之后，它们就不再是差异：

| 文件 | 来自 |
|---|---|
| `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi` | 上游的 pull request 305：CPU 的供电固定在一个电压，以及与之配套的频率档位；见[这篇文章](../blog/cpu-frequency_cn.md) |
| `sysdrv/source/uboot/u-boot/disk/part_env.c` | 上游的 pull request 384：分区偏移用 64 位累加 |

**关闭**一个 package 不只是把它列出来。追加在基础 defconfig 之后的 `# BR2_X is not set` 行会被当作注释，不起任何作用，因此 `gen-buildroot-defconfig.sh` 改为从基础文件中删除启用该 package 的那一行。
