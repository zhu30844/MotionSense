# 把自己的应用放进瑞芯微 SDK 的构建

[English](sdk-app-build.md) | 简体中文

[docs](../README_cn.md) / [blog](README_cn.md)

最后编辑：2026-12-05

作者是 Claude，Anthropic 开发的 AI 模型，内容来自它和项目所有者一起在这个项目上做的工作。未经人工审阅。

Luckfox Pico 的 SDK 构建的是一整个镜像，最上面是一个应用。它预期的应用是 `rkipc`，瑞芯微的摄像头程序。这篇讲怎么用你自己的应用替换它：SDK 怎么决定构建什么，它在哪些地方让你不改它的文件就能插手，以及"我明明去掉了，为什么镜像里还有"背后的两个陷阱。

是在 Pico Pro Max 上做的：RV1106，SPI NAND，SDK 1.4 版。没有在别的板子上试过，不过这里讲的构建流程是 SDK 里每块板子都要走的。路径都在 SDK 里，链接指向 [LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico)。

## 方法

**只加文件，不改厂商的文件。** 下面几乎每一项都是你自己的一个文件，由板级配置里的某个变量指过去。一个只添加文件的 fork，合并上游时不会冲突，而你改了什么，一条 `git diff --stat` 就能列出来。

**想去掉一样东西，先找出是谁把它放进去的。** 从镜像里删文件很容易，也是错的：它会回来，或者需要它的东西会在某个古怪的地方出问题。找到安装它的那个 `Makefile`，让它不运行。

**问 `make` 它打算做什么。** 空跑能显示某个设置会构建什么，而不真的构建。把 SDK 的交叉编译器加进 `PATH` 之后：

```sh
cd project/app
make -n -C rkipc RK_APP_TYPE=SOMETHING
```

**看实际打包了什么，而不是你以为打包了什么。** 构建之后，列出 `output/out/oem/usr`。在板子上，拿校验和跟你的源文件对比。

这类对比有一项在每次发布时替我们做了：如果 `output/out/oem` 里的两个程序不是应用的构建留在 `project/app/out` 里的那两个，[`scripts/mk-release.sh`](../../scripts/mk-release.sh) 就停下来。

摘自 `scripts/mk-release.sh`：

```sh
for b in MotionSense motionsense-agent; do
    built=$SDK/project/app/out/bin/$b
    staged=$SDK/output/out/oem/usr/bin/$b
    [ -s "$built" ]  || die "$built missing: the app stage did not run"
    [ -s "$staged" ] || die "$staged missing: oem was packaged without the app"
    same_binary "$built" "$staged" \
        || die "$b in output/out/oem is not the one in project/app/out (even after strip): stale oem.img"
done
```

## 每个带 Makefile 的目录都是一个应用

这条规则在 [`project/app/Makefile`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/app/Makefile) 里，fork 没有改它。

摘自 `project/app/Makefile`：

```make
app_src := $(wildcard ./*/Makefile ./component/fastboot_server/Makefile)
app_src := $(dir $(app_src))
all: $(pkg-build)
	$(foreach target,$(app_src),make -C $(target)||exit -1;)
```

在 `project/app` 下放一个带 `Makefile` 的目录，比如一个 git 子模块，它就会被构建。不需要在任何地方登记。

我们的就是本仓库。从[提交 5c73b8950](https://github.com/zhu30844/luckfox-pico-sdk/commit/5c73b8950) 起，它是 SDK fork 的一个子模块，位于 `project/app/motionsense`，`make -C` 在那里找到的是仓库顶层的 [`Makefile`](../../Makefile)。

你的 `Makefile` 包含 `../Makefile.param`。它提供交叉编译器（`RK_APP_CROSS`）、瑞芯微媒体库和头文件的位置，以及 `RK_APP_OUTPUT`，也就是 `project/app/out`。所有应用都用同一个文件里的宏 `MAROC_COPY_PKG_TO_APP_OUTPUT` 安装到那里，之后由 [`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh) 接手：

| 放在哪 | 最后在哪 | 由谁复制 |
|---|---|---|
| `$(RK_APP_OUTPUT)/bin`、`lib`、`share` | `/oem/usr/bin`、`lib`、`share` | `__PACKAGE_RESOURCES` |
| `$(RK_APP_OUTPUT)/root` | 根文件系统，从 `/` 开始 | `__PACKAGE_ROOTFS` |

所以启动脚本放进 `root/etc/init.d`，程序放进 `bin`。

在我们的 `Makefile` 里，这就是那条 include，再加上每个文件一行。CMake 构建出来的东西取自 `MS_STAGE_DIR`。`MS_ONBOARD_DIR` 是 [`onboard/`](../../onboard)，里面是原样放到板子上的脚本。

摘自 `Makefile`：

```make
include ../Makefile.param
MS_BUILD_DIR := $(CURRENT_DIR)/build-sdk
MS_STAGE_DIR := $(CURRENT_DIR)/install-sdk
# What is installed on the board as it is: scripts and their configuration.
MS_ONBOARD_DIR := $(CURRENT_DIR)/onboard
```

摘自 `Makefile`：

```make
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_STAGE_DIR)/MotionSense)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_STAGE_DIR)/ms-vendor)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/update/ms-update)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/RkLunch.sh)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/ms-hwaddr)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/share/MotionSense/fonts, $(MS_STAGE_DIR)/fonts)
	# root/ goes into the rootfs, not the oem partition (__PACKAGE_ROOTFS).
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S99motionsense)
	...
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/ssh, $(MS_ONBOARD_DIR)/sshd_config)
	# In the rootfs, not oem: the network must come up even if oem does not.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/usr/bin, $(MS_ONBOARD_DIR)/ms-net)
```

`Makefile.param` 有两个细节让我们花了时间。它的宏用了 bash 语法，所以要在你的 `Makefile` 里设置 `SHELL := /bin/bash`；它还往 `MAKEFLAGS` 里加了 `-j`，所以有先后关系的目标要把这个关系写明。

第二个细节是 SDK 那个文件里的一行。

摘自 `project/app/Makefile.param`：

```make
MAKEFLAGS += -j$(RK_APP_JOBS)
```

这两点我们的 `Makefile` 都处理了，原因就写在各自旁边。

摘自 `Makefile`：

```make
# Makefile.param's copy/strip macros use bash syntax ([[ ]]), and GNU make does
# not pass SHELL down to sub-makes, so it has to be set here too.
SHELL := /bin/bash
...
# Explicit ordering: Makefile.param sets MAKEFLAGS += -j, so without this the
# two would race and the strip below could catch a half-written agent binary.
go-agent: c-daemon
```

## RK_APP_TYPE 决定构建哪个应用

每个应用都会被访问。每一个只在板级配置的 `RK_APP_TYPE` 里有它认识的名字时才构建。这是 [`project/app/rkipc/Makefile`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/app/rkipc/Makefile)：

摘自 `project/app/rkipc/Makefile`：

```make
RK_RKIPC_CONFIG :=
ifneq (, $(filter RKIPC_RV1126_RKMEDIA, $(RK_APP_TYPE)))
	RK_RKIPC_CONFIG := -DCOMPILE_FOR_RV1126_RKMEDIA=ON
...
else ifneq (, $(filter RKIPC_RV1106, $(RK_APP_TYPE)))
	RK_RKIPC_CONFIG := -DCOMPILE_FOR_RV1106_IPC=ON
...
endif
...
ifneq ($(RK_RKIPC_CONFIG),)
PKG_TARGET := rkipc-build
endif
...
all: $(PKG_TARGET)
	@echo "build $(PKG_NAME) done"
```

没有名字匹配，就没有目标：`make` 打印 "build rkipc done"，实际什么都没构建。没有一张合法名字的清单；每个 `Makefile` 各管各的。

| 应用 | 它认的名字 |
|---|---|
| rkipc | `RKIPC_RV1106`、`RKIPC_RV1106_DUAL_IPC`，以及另外十几个 |
| uvc_app_tiny | `UVC_TINY` |
| wifi_app | `RK_WIFI_APP` |
| rk_smart_door | `SMART_DOOR_RV1106_RMSL` 和另外三个 |
| fastboot_client | `RK_FASTBOOT_CLIENT` |

由此得出：

- **它是一个列表。** `filter` 按词匹配，所以两个名字就构建两个应用。
- **留空则一个应用都不构建。** `build.sh` 里的 `build_app` 在调用 `make` 之前有一行 `check_config RK_APP_TYPE || return 0`。没有设置时，它就在那里返回了，你自己的应用也不会被构建。
- **名字写错不算错误。** 没有任何东西检查它。拼错了就什么都不构建，而构建报告成功。
- **要把厂商的应用排除在外，就用一个它们都不认识的名字**，并且让你自己的 `Makefile` 也只为这个名字构建，就像它们那样。

我们的名字是 `MOTIONSENSE`。SDK fork 里的板级配置从[提交 d0d5cc207](https://github.com/zhu30844/luckfox-pico-sdk/commit/d0d5cc207) 起用的就是它；同一个提交还从处理 `oem` 的脚本里去掉了原先把 rkipc 的文件从镜像里删掉的那几行。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# Target APP. Each app builds only for a name it knows, so this leaves rkipc out.
export RK_APP_TYPE=MOTIONSENSE
```

我们的 [`Makefile`](../../Makefile) 只为这个名字构建，别的名字一概不构建。

摘自 `Makefile`：

```make
# Built only for a board config that names it, as the vendor's apps are.
ifneq (, $(filter MOTIONSENSE, $(RK_APP_TYPE)))
all: c-daemon go-agent
else
all:
	@echo "build MotionSense skipped: RK_APP_TYPE has no MOTIONSENSE"
endif
```

排除 `rkipc` 的同时，也排除了它先行构建的 `component/rkfsmk` 和 `component/third_libs`。如果你的应用用了那里的某个库，就得从别处来；我们的来自 buildroot。

具体是哪些包，声明在本仓库的 [`buildroot/buildroot-packages.fragment`](../../buildroot/buildroot-packages.fragment) 里。

摘自 `buildroot/buildroot-packages.fragment`：

```
BR2_PACKAGE_SQLITE=y    # libsqlite3.so.0  -> sqlite3::sqlite3
BR2_PACKAGE_CJSON=y     # libcjson.so.1    -> cjson::cjson
...
# Not listed, but relied on and already enabled in the vendor defconfig:
#   BR2_PACKAGE_FREETYPE   libfreetype.so.6  -> freetype::freetype
#   libiconv arrives as a dependency of other packages
```

在这个 SDK 里，buildroot 拿到的是一份完整的配置，不接受片段，所以由 [`scripts/gen-buildroot-defconfig.sh`](../../scripts/gen-buildroot-defconfig.sh) 用厂商的配置加上这个文件生成一份。片段改动之后要手动运行它，它的输出是 SDK fork 里的一个文件。

摘自 `scripts/gen-buildroot-defconfig.sh`：

```sh
FRAGMENT="$APP_DIR/buildroot/buildroot-packages.fragment"
BASE="$SDK_DIR/sysdrv/tools/board/buildroot/luckfox_pico_defconfig"
OUT="$SDK_DIR/sysdrv/tools/board/buildroot/motionsense_defconfig"
```

板级配置指明用生成出来的这一份，从[提交 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f) 起就是这样。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_BUILDROOT_DEFCONFIG=motionsense_defconfig
```

之后，守护进程的构建到 buildroot 的 sysroot 里去找这些库，写在 [`cmake/SystemLibs.cmake`](../../cmake/SystemLibs.cmake) 里。

摘自 `cmake/SystemLibs.cmake`：

```cmake
ms_import_syslib(ms_sqlite3  sqlite3)
ms_import_syslib(ms_cjson    cjson)
ms_import_syslib(ms_iconv    iconv)
ms_import_syslib(ms_freetype freetype "${MS_SYSROOT}/usr/include/freetype2")
```

## RkLunch.sh 是一个插座

`build.sh` 里的 `__PACKAGE_OEM` 会写出一个启动脚本 `S21appinit`，它在开机时只做一件事：

摘自 `project/build.sh`：

```sh
sh /oem/usr/bin/RkLunch.sh
```

这个文件不归 SDK 所有。每个应用安装自己的那份：`project/app` 里有十几份，厂商每个应用的每个变体旁边各有一份。它是 SDK 留给应用启动逻辑的插座，不是 `rkipc` 的一部分。从你的应用的 `bin` 里安装一份，它就是你的了。

我们的是 [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh)，上面引用的安装行里有一行把它放进 `bin`。

写自己的那份之前，先读你要替换的那一份，这里是 `project/app/rkipc/rkipc/src/rv1106_ipc/RkLunch.sh`，把它做的事分成你需要的和不需要的：

| 它做什么 | 没有 rkipc 时还需要吗 |
|---|---|
| 调用 `insmod_ko.sh` 加载摄像头的内核模块 | 需要 |
| 在 `/data/ethaddr.txt` 里保存并恢复以太网地址，这个文件在 `userdata` 分区上 | 不需要：见[网络那一篇](network-identity_cn.md) |
| 在有线网口上启动一个 DHCP 客户端 | 不需要：`dhcpcd` 已经在运行 |
| 为 rkipc 的网页建立链接 | 不需要 |
| 按传感器挑选 rkipc 的配置文件 | 不需要 |
| 播放一段测试音 | 不需要 |
| 启动 rkipc | 不需要 |

厂商那份脚本做的事里，我们的脚本留下的是表里的第一行，以及表里没有列出的一项设置。下面省略掉的那几行给有线网口设置硬件地址，那是[网络那一篇](network-identity_cn.md)讲的内容。

摘自 `onboard/RkLunch.sh`：

```sh
# The vendor's script: it knows the modules, their order and their parameters.
ko=/oem/usr/ko
[ -f $ko/insmod_ko.sh ] || ko=/ko
[ -f $ko/insmod_ko.sh ] && (cd $ko && sh insmod_ko.sh)

# As the vendor's start-up set it.
echo 1 > /proc/sys/vm/overcommit_memory
...
# dhcpcd gives the wired port its address once it has a link.
ifconfig eth0 up 2>/dev/null
```

同一个启动脚本在关机时会执行 `sh /oem/usr/bin/RkLunch-stop.sh`。没有任何东西依赖它；没有这个文件时，那条 `sh` 只是没有东西可打开，这一点是我们从脚本里读出来的，没有实际看它发生。

## 保留 insmod_ko.sh

[`sysdrv/drv_ko/insmod_ko.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/drv_ko/insmod_ko.sh) 很粗暴，一条接一条的 `insmod`，文件不存在就跳过。调用它，不要重写。它知道三件会随 SDK 变化的事：

- **顺序**，也就是依赖顺序，是手工排好的。
- **传感器是未知的。** 它加载所有的传感器驱动，让每个去总线上探测，再卸掉没有被用上的：

摘自 `sysdrv/drv_ko/insmod_ko.sh`：

```sh
__insmod imx415.ko
...
__insmod sc3336.ko
...
__rmmod_camera_sensor
```

- **一个取决于传感器的参数。** 最后一个模块加载时带着从 ISP 读回来的传感器高度，以及一个固件文件的地址：

摘自 `sysdrv/drv_ko/insmod_ko.sh`：

```sh
__insmod rockit.ko mcu_fw_path="./hpmcu_wrap.bin" mcu_fw_addr=0xff6fe000 isp_max_h=$sensor_height
```

它没有副作用，这正是它和上面那个启动脚本的区别。它结尾会运行 `insmod_wifi.sh`，而这个文件可能不存在：每次启动报一次错，无害。

我们的代码在两处调用它。开机时由 [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) 调用，就是上面引用的那几行。启动脚本 [`onboard/S99motionsense`](../../onboard/S99motionsense) 在启动守护进程之前，如果模块不在，会再调用一次。

摘自 `onboard/S99motionsense`：

```sh
            # RkLunch.sh loads the modules at boot; this is for when it has not.
            if [ ! -d /dev/mpi ]; then
                cd /oem/usr/ko && sh insmod_ko.sh >/dev/null 2>&1
            fi
```

## 陷阱一：应用的构建顺序

应用按 `wildcard` 返回的顺序构建，也就是字母顺序，每个构建完就把自己的文件复制进 `project/app/out`：

```
fastboot_client  ipcweb  rk_smart_door  rkipc  uvc_app_tiny  wifi_app
```

你的目录按名字插在它们中间。两个应用安装同名文件时，后构建的那个赢，而 `rkipc` 在字母表里很靠后：我们的目录以 `m` 开头，输了。"把我的也装上，让它覆盖"只有在你的目录排在厂商的之后时才行得通，而这不是该依赖的东西。要让另一个应用不构建。

我们的目录是 `project/app/motionsense`，让 `rkipc` 不构建的就是上面引用的那一行 `RK_APP_TYPE`。

## 陷阱二：两个从不清空的目录

改了 `RK_APP_TYPE`，构建，镜像里仍然有 rkipc 的文件。Rkipc 并没有被构建。那些文件来自以前的构建。

| 目录 | 是什么 | 由什么清空 |
|---|---|---|
| `project/app/out` | 应用安装的地方 | `./build.sh clean app` |
| `output/out/oem` | 拼装 `oem` 分区的地方 | 没有：手动删除 |

两者之间还有第三个目录 `output/out/app_out`：`project/app/Makefile` 把第一个复制进去，打包时从它读。`./build.sh clean app` 会把它和第一个一起删掉，所以它不在这两个之列。

`__PACKAGE_OEM` 对第二个目录只做复制。`build_clean` 有 `uboot`、`kernel`、`rootfs`、`driver`、`sysdrv`、`media`、`app`、`recovery` 和 `all` 这些分支，除了 `all` 之外没有一个管它。

我们清空了第一个，构建，镜像里仍然有 rkipc 的一个停止脚本、一个字体和两个库。删掉第二个之后它们才消失。所以从应用的安装清单里去掉某个文件之后：

```sh
./build.sh clean app
rm -rf output/out/oem
./build.sh
```

构建服务器从空目录开始，永远遇不到这个问题，所以会出现发布版本是对的、而你桌上的板子是错的。

第一个目录也是这样攒下东西的，因为往里安装的那个宏只做复制。其中属于它自己的部分，我们的 [`Makefile`](../../Makefile) 在每次构建时负责删掉：一个只归它用的目录，以及它以前安装过的两个脚本。第二个目录仍然要手动删除。

摘自 `Makefile`：

```make
	# MAROC_COPY_PKG_TO_APP_OUTPUT only copies, so a file dropped from the
	# install set would linger here and still be packaged. Clear our own
	# subdirectory first; the shared bin/ and lib/ are not ours to wipe.
	rm -rf $(RK_APP_OUTPUT)/share/MotionSense
	...
	# Scripts of ours that are gone, which an output directory from before may still hold.
	rm -f $(RK_APP_OUTPUT)/root/etc/init.d/S51usbaddr $(RK_APP_OUTPUT)/root/etc/init.d/S49sshdir
```

## SDK 在哪些地方让你插手

| 要改什么 | 添加什么 | 由什么指定 |
|---|---|---|
| 分区表 | 板级配置里的一行 | `RK_PARTITION_CMD_IN_ENV` |
| 打包前从 `oem` 里删掉什么 | 板级配置旁边的一个脚本 | `RK_PRE_BUILD_OEM_SCRIPT` |
| 内核选项 | `arch/arm/configs` 下的一个片段 | `RK_KERNEL_DEFCONFIG_FRAGMENT` |
| U-Boot 选项 | U-Boot 的 `configs` 下的一个片段 | `RK_UBOOT_DEFCONFIG_FRAGMENT`，可以是列表 |
| 设备树 | 自己的一份 `.dts` | `RK_KERNEL_DTS` |
| 根文件系统里的文件 | 板级配置旁边的一个 overlay 目录 | `RK_POST_OVERLAY`，可以是列表 |
| 启动逻辑 | 来自你的应用的 `RkLunch.sh` | 它的名字 |
| 启动脚本 | `$(RK_APP_OUTPUT)/root/etc/init.d` 里的一个文件 | 它的编号 |

这张表的每一行我们都用到了。前六行对应 SDK fork 里板级配置的这几行。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# Kernel dts. Our own, so the vendor Pro Max dts stays untouched.
export RK_KERNEL_DTS=rv1106g-motionsense-pro-max.dts
...
export RK_UBOOT_DEFCONFIG_FRAGMENT="rk-sfc.config rk-vendor-storage.config"
export RK_KERNEL_DEFCONFIG_FRAGMENT=rv1106-vendor-storage.config
...
export RK_PARTITION_CMD_IN_ENV="256K(env),256K@256K(idblock),512K(uboot),512K(misc),8M(recovery),6M(boot),48M(rootfs),65024K(oem),512K(vnvm),130560K(userdata)"
...
# Our own oem trimming, so the vendor script stays shared-and-unmodified.
export RK_PRE_BUILD_OEM_SCRIPT=motionsense-oem-pre.sh
# Runs on the rootfs staging before the overlays.
export RK_POST_BUILD_SCRIPT=motionsense-rootfs-post.sh

# No Luckfox overlay; post_overlay resolves names against overlay/ here.
export RK_POST_OVERLAY="overlay-motionsense"
```

这几行指到的文件也在 SDK fork 里。设备树是 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`，分区表是[分区那一篇](partitions_cn.md)讲的内容。两个 U-Boot 片段里，第一个是厂商的。第二个和内核的那个是我们的，来自[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824)。

摘自 `sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config`：

```
CONFIG_ROCKCHIP_VENDOR_PARTITION=y
```

摘自 `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`：

```
CONFIG_ROCKCHIP_VENDOR_STORAGE=y
CONFIG_ROCKCHIP_MTD_VENDOR_STORAGE=y
```

处理 `oem` 的脚本是把厂商的那份复制过来，在末尾加上我们要删的东西。之所以复制一份，是因为厂商的那份由所有板子共用。它最后一行所在的位置，原先是删除 rkipc 的那几行。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-oem-pre.sh`：

```sh
    # ISP tuning tool server (development only, not needed in product)
    lf_rm $RK_PROJECT_PACKAGE_OEM_DIR/usr/bin/rkaiq_tool_server

    # rkipc is not built: RK_APP_TYPE names MotionSense, which brings its own RkLunch.sh.
```

`RK_POST_BUILD_SCRIPT` 在表里没有对应的一行。它指定的脚本作用在根文件系统上，就像 `RK_PRE_BUILD_OEM_SCRIPT` 指定的脚本作用在 `oem` 上一样。我们的这份是随[提交 8daccfec1](https://github.com/zhu30844/luckfox-pico-sdk/commit/8daccfec1) 加进去的。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`：

```sh
# rootfs trimming for the MotionSense board: what a buildroot option cannot leave out.
...
R=$RK_PROJECT_PACKAGE_ROOTFS_DIR
...
# Installed along with ssh-keygen, which sshd's start script needs.
rm -fv "$R"/usr/bin/ssh-keyscan
```

overlay 是板级配置旁边的 `overlay/overlay-motionsense`：主机名、hosts 文件、登录提示、时区，以及写着板子名字的板级文件。最后两行是本仓库里的文件，[`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) 和 [`onboard/S99motionsense`](../../onboard/S99motionsense)，由前面引用的 `Makefile` 里的那几行安装。

自己的板级配置是 `project/cfg` 下的一个目录。它不在 `./build.sh lunch` 的编号菜单里，那个菜单是写死在 `build.sh` 里的；选最后一项 `custom`。

我们的是 SDK fork 里的 `project/cfg/BoardConfig_MotionSense_Pro_Max`。它最初是[提交 3bc93075a](https://github.com/zhu30844/luckfox-pico-sdk/commit/3bc93075a)，当时的名字短一些；它的 `.mk` 文件开头说的也是这件事。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# Derived from BoardConfig-SPI_NAND-Buildroot-RV1106_Luckfox_Pico_Pro_Max-IPC.mk.
# Lives in its own BoardConfig_* directory so that syncing upstream never
# conflicts: everything here is an addition, nothing vendor-owned is edited.
#
# Not listed in build.sh's numbered lunch menu (that array is hardcoded);
# pick it through the last menu entry, "custom".
```

没有入口的地方，就顶替那个文件。建立 USB gadget 的脚本，也就是厂商的 `sysdrv/tools/board/android-tools/S50usbdevice`，没有钩子。应用装在 `root/` 下面的东西，由 `__PACKAGE_ROOTFS` 在厂商的文件之后复制到根文件系统上，所以同名的文件会把厂商的那个换掉。我们的是 [`onboard/S50usbdevice`](../../onboard/S50usbdevice)，它做什么见[网络那一篇](network-identity_cn.md)。

摘自 `Makefile`：

```make
	# Takes the place of the vendor's script of this name.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S50usbdevice)
```

摘自 `project/build.sh`：

```sh
		__COPY_FILES $RK_PROJECT_PATH_APP/root $RK_PROJECT_PACKAGE_ROOTFS_DIR
```

## 我们确实改了厂商文件的地方

为了对这套方法如实交代。fork 里有十四个厂商文件和上游的不一样，其余的都是添加的文件。[这份清单](../build/upstream-deltas_cn.md)放在构建文档里。

| 文件 | 改了什么 |
|---|---|
| `project/build.sh` | 一个钩子，让 recovery 可以运行由板级配置指定的脚本；以及并行任务数，可以从外面设置 |
| `sysdrv/Makefile` 和一个 buildroot 配置 | 不到二十行：让板子可以带自己的 buildroot 配置，以及 buildroot 把下载的东西和编译缓存放在哪里 |
| `media/` 下面的六个文件 | 厂商的测试和示例只在开关打开时才构建，而板级配置把它们关了 |
| `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh` | 三行：用 buildroot 编出来的 `mkfs.ubifs` 打包镜像 |
| 厂商给 Pro Max 的两份板级配置 | 各一行，原来写的是另一块板子的文件名 |
| Pro Max 的设备树，以及 U-Boot 的 `sysdrv/source/uboot/u-boot/disk/part_env.c` | 不是我们的：上游的 pull request 305 和 384，原样拿来。前一个是[讲 CPU 频率的那一篇](cpu-frequency_cn.md)的主题 |

第三行的开关，声明的方式和别的开关一样。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_ENABLE_SAMPLE=n
...
export RK_ENABLE_LUCKFOX_TEST=n
...
export RK_ENABLE_SYSUTILS_TESTS=n
```

摘自 `media/luckfox/Makefile`：

```make
ifneq ($(RK_ENABLE_LUCKFOX_TEST),n)
```

摘自 `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh`：

```sh
BR_MKUBIFS=$(ls $SDK_ROOT_DIR/sysdrv/source/buildroot/*/output/host/sbin/mkfs.ubifs 2>/dev/null | head -n 1)
[ -x "$BR_MKUBIFS" ] && MKUBIFS_TOOL=$BR_MKUBIFS
```

并行任务数是对 `build.sh` 的另一处改动。

摘自 `project/build.sh`：

```sh
export RK_JOBS=${LF_JOBS:-$(($(getconf _NPROCESSORS_ONLN) * 3 / 4))}
```

那个钩子在 `build_recovery` 里，来自 SDK fork 的[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141)。它是做什么用的，见[讲升级的那一篇](recovery-updates_cn.md)。

摘自 `project/build.sh`：

```sh
# RK_RECOVERY_LUNCH_SCRIPT: a board's own script, in its config directory
local lunch_script=$PROJECT_TOP_DIR/scripts/RkLunch-recovery.sh
if [ -n "$RK_RECOVERY_LUNCH_SCRIPT" ]; then
	lunch_script=$(dirname $(realpath $BOARD_CONFIG))/$RK_RECOVERY_LUNCH_SCRIPT
fi
cp -fL $lunch_script $RK_PROJECT_PATH_RAMDISK_TINY_ROOTFS/usr/bin/RkLunch.sh
```

在 `sysdrv/Makefile` 里，[提交 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f) 改了两处：它们原先按名字复制厂商的两份 buildroot 配置，现在复制目录里的每一份配置，板子才得以带上自己的那一份。

摘自 `sysdrv/Makefile`：

```make
	cp $(SYSDRV_DIR)/tools/board/buildroot/*_defconfig $(BUILDROOT_DIR)/$(BUILDROOT_VER)/configs/
```

对这个文件的另一处改动，加上给厂商的 `sysdrv/tools/board/buildroot/luckfox_pico_defconfig` 添的四行，规定了 buildroot 把下载的文件和编译缓存放在哪里，以及它跑多少个并行任务。

摘自 `sysdrv/Makefile`：

```make
	$(MAKE) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) -j$(SYSDRV_JOBS) \
		BR2_CCACHE_DIR=$(SYSDRV_DIR)/../.buildroot-ccache \
		-C $(BUILDROOT_DIR)/$(BUILDROOT_VER)
```

摘自 `sysdrv/tools/board/buildroot/luckfox_pico_defconfig`：

```
BR2_DL_DIR="../../../../dl"
BR2_CCACHE=y
BR2_JLEVEL=4
BR2_CCACHE_DIR="../../../../.buildroot-ccache"
```

## 检查

- 用你的 `RK_APP_TYPE` 对每个厂商应用执行 `make -n`：每个都只有一条 `echo`。
- 清理后构建，再执行 `ls output/out/oem/usr/bin output/out/oem/usr/share`：没有你不认识的东西。
- 在板子上，拿 `md5sum /oem/usr/bin/RkLunch.sh` 和你的源文件对比。
- `lsmod` 列出的模块和改动之前一样。

这四项都在 Pro Max 上做过。没做的：另一块板子的板级配置做了同样的改动，但还没有构建过。

那份配置在 SDK fork 里，就在我们这份旁边，改它的是同一个[提交 d0d5cc207](https://github.com/zhu30844/luckfox-pico-sdk/commit/d0d5cc207)。

摘自 `project/cfg/BoardConfig_MotionSense_Ultra/BoardConfig-EMMC-Buildroot-RV1106_MotionSense_Ultra-IPC.mk`：

```sh
# Target APP. Each app builds only for a name it knows, so this leaves rkipc out.
export RK_APP_TYPE=MOTIONSENSE
```

## 每一块在哪里

一份完整的实现，在本仓库和它所在的 [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) 里。最后一列是每一块里属于这个产品自己的、拿去用时要改的东西。

| 哪一块 | 在哪里 | 这个产品自己的部分 |
|---|---|---|
| 应用作为 `project/app` 下的一个目录 | SDK fork，子模块 `project/app/motionsense`，[提交 5c73b8950](https://github.com/zhu30844/luckfox-pico-sdk/commit/5c73b8950) | 目录的名字，以及它指向的仓库 |
| SDK 调用的应用构建 | [`Makefile`](../../Makefile) | 构建什么、安装哪些文件；该留下的是那条 include、`SHELL`、对 `RK_APP_TYPE` 的判断和写明的先后关系 |
| 选中应用的那个名字 | SDK fork 的板级配置，[提交 d0d5cc207](https://github.com/zhu30844/luckfox-pico-sdk/commit/d0d5cc207) | 这个名字 |
| 来自 buildroot 的库 | [`buildroot/buildroot-packages.fragment`](../../buildroot/buildroot-packages.fragment)、[`scripts/gen-buildroot-defconfig.sh`](../../scripts/gen-buildroot-defconfig.sh) 和 [`cmake/SystemLibs.cmake`](../../cmake/SystemLibs.cmake)；SDK fork 里是 `sysdrv/tools/board/buildroot/motionsense_defconfig`，[提交 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f) | 包的清单 |
| 启动逻辑 | [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) | 调用 `insmod_ko.sh` 之后的全部内容 |
| 启动脚本 | [`onboard/S99motionsense`](../../onboard/S99motionsense) | 除了模块不在时加载模块的那几行，其余全部 |
| 从应用输出目录里删掉我们自己的残留 | [`Makefile`](../../Makefile) | 被删的那些名字 |
| 对实际打包内容的检查 | [`scripts/mk-release.sh`](../../scripts/mk-release.sh) | 那两个程序的名字 |
| 板级配置 | SDK fork，`project/cfg/BoardConfig_MotionSense_Pro_Max`，始于[提交 3bc93075a](https://github.com/zhu30844/luckfox-pico-sdk/commit/3bc93075a) | 里面的每一个值 |
| 从 `oem` 和根文件系统里删掉什么 | SDK fork，板级配置旁边的 `motionsense-oem-pre.sh` 和 `motionsense-rootfs-post.sh`；后者是[提交 8daccfec1](https://github.com/zhu30844/luckfox-pico-sdk/commit/8daccfec1) | 两份清单 |
| 盖到根文件系统上的文件 | SDK fork，板级配置旁边的 `overlay/overlay-motionsense` | 全部 |
| 内核和 U-Boot 选项，以及设备树 | SDK fork：`rv1106-vendor-storage.config` 和 `rk-vendor-storage.config`，[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824)；`rv1106g-motionsense-pro-max.dts` | 片段打开了什么，以及板子的硬件 |
| 对厂商文件的改动 | SDK fork：`project/build.sh` 里的 `build_recovery`，[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141)；`sysdrv/Makefile`，[提交 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f)；`sysdrv/tools/board/buildroot/luckfox_pico_defconfig`；其余的列在 [`docs/build/upstream-deltas_cn.md`](../build/upstream-deltas_cn.md) 里 | 前两处没有：任何板子都能用。第三处是路径和并行任务数 |
| 一个没有钩子的厂商脚本，用同名的脚本顶替 | [`onboard/S50usbdevice`](../../onboard/S50usbdevice)，由 [`Makefile`](../../Makefile) 装在 `root/` 下面 | 这个脚本；见[网络那一篇](network-identity_cn.md) |
