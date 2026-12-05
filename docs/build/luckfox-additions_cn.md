# Luckfox 在 Rockchip SDK 之上添加的内容

[English](luckfox-additions.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-05

hook 与 overlay 机制来自 Rockchip；填充这些机制的脚本来自 Luckfox，全部位于 `project/cfg/BoardConfig_IPC/`。

| 脚本 | Hook | 使用者 |
|---|---|---|
| `luckfox-buildroot-oem-pre.sh` | `RK_PRE_BUILD_OEM_SCRIPT` | 11 个板级配置 |
| `luckfox-buildroot-nocsi-oem-pre.sh` | 同上 | 2 个（无摄像头的开发板） |
| `luckfox-glibc-oem-pre.sh` | 同上 | 目前无 |
| `luckfox-userdata-pre.sh` | `RK_PRE_BUILD_USERDATA_SCRIPT` | 14 个板级配置 |
| `luckfox-rv1106-tb-spi_nand-post.sh` | `RK_POST_BUILD_SCRIPT` | SPI NAND fastboot 配置 |
| `luckfox-rv1106-tb-emmc-post.sh` | 同上 | eMMC fastboot 配置 |
| `luckfox-systemd-off-modem-post.sh` | 同上 | 目前无 |

各 `*-oem-pre.sh` 脚本结构相同：一个 `lf_rm` 辅助函数，加一个从 `$RK_PROJECT_PACKAGE_OEM_DIR` 中删除内容的 `remove_data()`——删除 AIISP 模型、`libdrm`、`libkms`、`libfreetype`、`libiconv`、`librkAVS`、`libjpeg`、`libpng` 以及 vqe 数据文件。`motionsense-oem-pre.sh` 就是该文件再加上本开发板自己的删除项。

`luckfox-userdata-pre.sh` 从 userdata staging 中删除 `*.sh` 和 `*.bmp`。

fastboot 的 `*-post.sh` 脚本更大：它们把 `usr/ko` 裁剪到快速启动所需的模块，并按保留列表精简 oem 目录树。

overlay 位于同一目录下的 `overlay/`：

| Overlay | 安装内容 |
|---|---|
| `overlay-luckfox-config` | `usr/bin/luckfox-config` 和两个 init 脚本：`S99luckfoxconfigload`（启动时运行 `luckfox-config load`）和 `S99luckfoxcustomoverlay` |
| `overlay-luckfox-buildroot-init` | `S50sshd`、`S60micinit`、`S99hciinit`、`S99python`、`S99rtcinit`、`S99usb0config`、`etc/profile`、`usr/bin/iomux` |
| `overlay-luckfox-buildroot-shadow` | `etc/shadow`、`etc/ssh/sshd_config`、`etc/samba/{smb.conf,smbpasswd}` |
| `overlay-luckfox-wifibt-firmware` | rtl8723b 固件 blob |
| `overlay-luckfox-fastboot`、`-buildroot-tiny` | 为快速启动精简的 `etc/inittab`、`etc/fstab` |
| `-buildroot-86panel`、`-rgb`、`-webbee`、`-sim7600g`、`-ppp`、`-glibc-*` | 其他 Luckfox 开发板 |

Pro Max 的镜像一个都不用。`luckfox-config` 在启动时重新分配排针引脚，而底板的引脚已固定在设备树里。其余的大多在这个镜像里什么都不做（没有 Python、`amixer`、`hciattach` 和 samba 可供它们操作），`S99rtcinit` 则会在发现 RTC 未设置时往里写 2024-01-01。仍然需要的部分现在是 MotionSense 自己的，由它的 `Makefile` 安装：

| 原来 | 现在 |
|---|---|
| `S99usb0config` 给 `usb0` 设 `172.32.0.93`，并在重新插线后恢复 gadget | 我们自己的 `S50usbdevice`，以及 `ms-net` |
| `S50sshd` 里对 `/var/empty` 的 `chown` | 镜像里的文件归 root 之后就不需要了；`S50sshd` 用 buildroot 自带的 |
| 带 `PermitRootLogin yes` 的 `etc/ssh/sshd_config` | 本仓库里的 `sshd_config` |
| 带 root 密码的 `etc/shadow` | `buildroot-packages.fragment` 里的 `BR2_TARGET_GENERIC_ROOT_PASSWD` |
| `etc/profile` | buildroot 自带的 |

`./build.sh firmware` 不会清空暂存目录 `output/out/rootfs_uclibc_rv1106`，所以某个 overlay 被去掉后，它的文件仍会留在镜像里，直到 `./build.sh rootfs` 把这个目录重新解包一遍。

Luckfox 还在 `build.sh` 本身中添加了：`LF_*` 板级配置变量（`LF_TARGET_ROOTFS`、`LF_BOOT_MEDIA`、`LF_HARDWARE`、`LF_SYSTEM`、`LF_ORIGIN_BOARD_CONFIG`、`LF_WIFI_SSID`/`LF_WIFI_PSK`、`LF_ENABLE_SPI_NAND_FAST_BOOT`），由这些数组生成的 `lunch` 菜单，以及为 SD 卡启动介质打包 `sd_update.img` 的 `lf_blkenvpackage`。

这里的 `Makefile` 是一个薄封装。它 include `../Makefile.param` 以获得交叉工具链和 media 路径，然后驱动与独立构建流程相同的 CMake 构建。若把它复制到别处，有两个细节会出问题：

- `CURRENT_DIR` 必须在 `include ../Makefile.param` *之前* 求值；后者会引入 `.BoardConfig.mk`，否则 `$(lastword $(MAKEFILE_LIST))` 会指向它。
- 必须设置 `SHELL := /bin/bash`。`Makefile.param` 的复制和 strip 宏使用 `[[ ]]`，而 GNU make 不会把 `SHELL` 传递给子 make。
