# Putting your own app in the Rockchip SDK's build

English | [简体中文](sdk-app-build_cn.md)

[docs](../README.md) / [blog](README.md)

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from work it did on this
project with its owner. Not reviewed by a person.

The Luckfox Pico SDK builds a whole image, with an application on top. The
application it expects is `rkipc`, Rockchip's camera program. This is how to
replace it with your own: how the SDK decides what to build, the places it
lets you in without changing its files, and the two traps behind "I removed
it, why is it still in the image".

Done on a Pico Pro Max: RV1106, SPI NAND, version 1.4 of the SDK. It was
tried on no other board, though the build it describes is the one every board
in the SDK goes through. Paths are in the SDK, linked to
[LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico).

## Method

**Add files; do not edit the vendor's.** Nearly everything below is a file of
your own that a variable in the board configuration points at. A fork that
only adds files merges upstream without conflicts, and what you changed can
be listed with one `git diff --stat`.

**Before removing something, find who puts it there.** Deleting a file from
the image is easy and wrong: it comes back, or the thing that wanted it
breaks in an odd place. Find the `Makefile` that installs it and make that
not run.

**Ask `make` what it would do.** A dry run shows what a setting builds
without building it. With the SDK's cross compiler on `PATH`:

```sh
cd project/app
make -n -C rkipc RK_APP_TYPE=SOMETHING
```

**Look at what was packed, not at what you meant to pack.** After a build,
list `output/out/oem/usr`. On the board, compare checksums with your source.

One comparison of this kind is made for us at every release:
[`scripts/mk-release.sh`](../../scripts/mk-release.sh) stops when the two
programs in `output/out/oem` are not the ones the app's build left in
`project/app/out`.

From `scripts/mk-release.sh`:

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

## Every directory with a Makefile is an app

The rule is in
[`project/app/Makefile`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/app/Makefile),
which the fork does not change.

From `project/app/Makefile`:

```make
app_src := $(wildcard ./*/Makefile ./component/fastboot_server/Makefile)
app_src := $(dir $(app_src))
all: $(pkg-build)
	$(foreach target,$(app_src),make -C $(target)||exit -1;)
```

Put a directory with a `Makefile` under `project/app`, a git submodule for
instance, and it is built. Nothing has to be registered anywhere.

Ours is this repository. It is a submodule of the SDK fork at
`project/app/motionsense`, since
[commit 5c73b8950](https://github.com/zhu30844/luckfox-pico-sdk/commit/5c73b8950),
and what `make -C` finds there is the [`Makefile`](../../Makefile) at its
top.

Your `Makefile` includes `../Makefile.param`. It gives the cross compiler
(`RK_APP_CROSS`), where Rockchip's media libraries and headers are, and
`RK_APP_OUTPUT`, which is `project/app/out`. Every app installs there, with
the macro `MAROC_COPY_PKG_TO_APP_OUTPUT` from the same file, and
[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh)
takes it from there:

| Put it in | It ends up in | Copied by |
|---|---|---|
| `$(RK_APP_OUTPUT)/bin`, `lib`, `share` | `/oem/usr/bin`, `lib`, `share` | `__PACKAGE_RESOURCES` |
| `$(RK_APP_OUTPUT)/root` | The root file system, from `/` | `__PACKAGE_ROOTFS` |

So an init script goes in `root/etc/init.d`, and a program in `bin`.

In our `Makefile` that is the include and one line for each file. What CMake
built is taken from `MS_STAGE_DIR`. `MS_ONBOARD_DIR` is
[`onboard/`](../../onboard), the scripts that go onto the board as they are.

From `Makefile`:

```make
include ../Makefile.param
MS_BUILD_DIR := $(CURRENT_DIR)/build-sdk
MS_STAGE_DIR := $(CURRENT_DIR)/install-sdk
# What is installed on the board as it is: scripts and their configuration.
MS_ONBOARD_DIR := $(CURRENT_DIR)/onboard
```

From `Makefile`:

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

Two details of `Makefile.param` cost us time. Its macros use bash syntax, so
set `SHELL := /bin/bash` in your `Makefile`; and it adds `-j` to `MAKEFLAGS`,
so targets with an order between them need it stated.

The second is one line of the SDK's file.

From `project/app/Makefile.param`:

```make
MAKEFLAGS += -j$(RK_APP_JOBS)
```

Our `Makefile` answers both, each with its reason beside it.

From `Makefile`:

```make
# Makefile.param's copy/strip macros use bash syntax ([[ ]]), and GNU make does
# not pass SHELL down to sub-makes, so it has to be set here too.
SHELL := /bin/bash
...
# Explicit ordering: Makefile.param sets MAKEFLAGS += -j, so without this the
# two would race and the strip below could catch a half-written agent binary.
go-agent: c-daemon
```

## RK_APP_TYPE picks the app

Every app is visited. Each builds only when the board configuration's
`RK_APP_TYPE` holds a name it knows. This is
[`project/app/rkipc/Makefile`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/app/rkipc/Makefile):

From `project/app/rkipc/Makefile`:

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

No name matched, no target: `make` prints "build rkipc done" and has built
nothing. There is no list of valid names; each `Makefile` holds its own.

| App | Names it answers to |
|---|---|
| rkipc | `RKIPC_RV1106`, `RKIPC_RV1106_DUAL_IPC`, and a dozen more |
| uvc_app_tiny | `UVC_TINY` |
| wifi_app | `RK_WIFI_APP` |
| rk_smart_door | `SMART_DOOR_RV1106_RMSL` and three more |
| fastboot_client | `RK_FASTBOOT_CLIENT` |

What follows from that:

- **It is a list.** `filter` matches words, so two names build two apps.
- **Empty builds no app at all.** `build_app` in `build.sh` has
  `check_config RK_APP_TYPE || return 0` ahead of its `make`. Unset, it
  returns there,
  and your own app is not built either.
- **A wrong name is not an error.** Nothing checks it. A typo builds nothing
  and the build reports success.
- **To leave the vendor's apps out, use a name none of them knows**, and have
  your own `Makefile` build only for that name, as theirs do.

Our name is `MOTIONSENSE`. The board configuration in the SDK fork has had
it since
[commit d0d5cc207](https://github.com/zhu30844/luckfox-pico-sdk/commit/d0d5cc207),
which also took out of the `oem` script the lines that had been deleting
rkipc's files from the image.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# Target APP. Each app builds only for a name it knows, so this leaves rkipc out.
export RK_APP_TYPE=MOTIONSENSE
```

Our [`Makefile`](../../Makefile) builds for that name and for no other.

From `Makefile`:

```make
# Built only for a board config that names it, as the vendor's apps are.
ifneq (, $(filter MOTIONSENSE, $(RK_APP_TYPE)))
all: c-daemon go-agent
else
all:
	@echo "build MotionSense skipped: RK_APP_TYPE has no MOTIONSENSE"
endif
```

Leaving `rkipc` out also leaves out what it builds first,
`component/rkfsmk` and `component/third_libs`. If your app took a library
from there, it has to come from somewhere else; ours come from buildroot.

Which packages those are is declared in this repository, in
[`buildroot/buildroot-packages.fragment`](../../buildroot/buildroot-packages.fragment).

From `buildroot/buildroot-packages.fragment`:

```
BR2_PACKAGE_SQLITE=y    # libsqlite3.so.0  -> sqlite3::sqlite3
BR2_PACKAGE_CJSON=y     # libcjson.so.1    -> cjson::cjson
...
# Not listed, but relied on and already enabled in the vendor defconfig:
#   BR2_PACKAGE_FREETYPE   libfreetype.so.6  -> freetype::freetype
#   libiconv arrives as a dependency of other packages
```

In this SDK buildroot is given one whole configuration and takes no
fragments, so
[`scripts/gen-buildroot-defconfig.sh`](../../scripts/gen-buildroot-defconfig.sh)
writes one from the vendor's and that file. It is run by hand after the
fragment changes, and its output is a file of the SDK fork.

From `scripts/gen-buildroot-defconfig.sh`:

```sh
FRAGMENT="$APP_DIR/buildroot/buildroot-packages.fragment"
BASE="$SDK_DIR/sysdrv/tools/board/buildroot/luckfox_pico_defconfig"
OUT="$SDK_DIR/sysdrv/tools/board/buildroot/motionsense_defconfig"
```

The board configuration names the result, since
[commit 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_BUILDROOT_DEFCONFIG=motionsense_defconfig
```

The daemon's build then looks for the libraries in buildroot's sysroot, in
[`cmake/SystemLibs.cmake`](../../cmake/SystemLibs.cmake).

From `cmake/SystemLibs.cmake`:

```cmake
ms_import_syslib(ms_sqlite3  sqlite3)
ms_import_syslib(ms_cjson    cjson)
ms_import_syslib(ms_iconv    iconv)
ms_import_syslib(ms_freetype freetype "${MS_SYSROOT}/usr/include/freetype2")
```

## RkLunch.sh is a socket

`__PACKAGE_OEM` in `build.sh` writes an init script, `S21appinit`, that does
one thing at boot:

From `project/build.sh`:

```sh
sh /oem/usr/bin/RkLunch.sh
```

The SDK does not own that file. Each app installs its own: there are more
than a dozen in `project/app`, one beside each variant of each vendor app.
It is the SDK's socket for an app's start-up, not a part of `rkipc`. Install
one from your app's `bin` and it is yours.

Ours is [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh), and one of the
install lines quoted above puts it in `bin`.

Before writing yours, read the one you are replacing, here
`project/app/rkipc/rkipc/src/rv1106_ipc/RkLunch.sh`, and sort what it does
into what you need and what you do not:

| It does | Needed without rkipc |
|---|---|
| Calls `insmod_ko.sh` to load the camera's kernel modules | Yes |
| Saves and restores the Ethernet address in `/data/ethaddr.txt`, which is on the `userdata` partition | No: see [the network post](network-identity.md) |
| Starts a DHCP client on the wired port | No: `dhcpcd` already runs |
| Makes links for rkipc's web pages | No |
| Picks an rkipc configuration by sensor | No |
| Plays a test sound | No |
| Starts rkipc | No |

What our script keeps of the vendor's is the table's first row and one
setting that the table does not list. The lines left out below give the wired
port its hardware address, which is the subject of
[the network post](network-identity.md).

From `onboard/RkLunch.sh`:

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

The same init script runs `sh /oem/usr/bin/RkLunch-stop.sh` at shutdown.
Nothing depends on it; without the file that `sh` has nothing to open, which
we read from the script and did not watch happen.

## Keep insmod_ko.sh

[`sysdrv/drv_ko/insmod_ko.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/drv_ko/insmod_ko.sh)
is crude, one `insmod` after another, each skipped if the file is missing.
Call it; do not rewrite it. It knows three things that change with the SDK:

- **The order**, which is the dependency order, worked out by hand.
- **The sensor is unknown.** It loads every sensor driver, lets each probe
  the bus, then unloads those nothing is using:

From `sysdrv/drv_ko/insmod_ko.sh`:

```sh
__insmod imx415.ko
...
__insmod sc3336.ko
...
__rmmod_camera_sensor
```

- **A parameter that depends on the sensor.** The last module is loaded with
  the sensor's height, read back from the ISP, and the address of a firmware
  file:

From `sysdrv/drv_ko/insmod_ko.sh`:

```sh
__insmod rockit.ko mcu_fw_path="./hpmcu_wrap.bin" mcu_fw_addr=0xff6fe000 isp_max_h=$sensor_height
```

It has no side effects, which is what sets it apart from the start-up script
above. It ends by running `insmod_wifi.sh`, which may not exist: one error at
each boot, harmless.

Ours calls it in two places. [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh)
does at boot, in the lines quoted above. The init script,
[`onboard/S99motionsense`](../../onboard/S99motionsense), does once more
before it starts the daemon, if the modules are not there.

From `onboard/S99motionsense`:

```sh
            # RkLunch.sh loads the modules at boot; this is for when it has not.
            if [ ! -d /dev/mpi ]; then
                cd /oem/usr/ko && sh insmod_ko.sh >/dev/null 2>&1
            fi
```

## Trap one: the order of the apps

The apps build in the order `wildcard` returns, which is alphabetical, and
each copies its files into `project/app/out` as it finishes:

```
fastboot_client  ipcweb  rk_smart_door  rkipc  uvc_app_tiny  wifi_app
```

Your directory takes its place among these by its name. When two apps
install a file of the same name, the later one wins, and `rkipc` is late in
the alphabet: ours began with `m` and lost. "Install mine too and let it
overwrite" works only if your directory sorts after the vendor's, and that
is not something to depend on. Make the other app not build.

Our directory is `project/app/motionsense`, and what keeps `rkipc` from
building is the `RK_APP_TYPE` line quoted above.

## Trap two: two directories that never empty

Change `RK_APP_TYPE`, build, and the image still has rkipc's files. Rkipc
was not built. The files are from an earlier build.

| Directory | Is | Emptied by |
|---|---|---|
| `project/app/out` | Where apps install | `./build.sh clean app` |
| `output/out/oem` | Where the `oem` partition is put together | Nothing: delete it by hand |

Between the two is a third, `output/out/app_out`: `project/app/Makefile`
copies the first into it, and the packing reads from it. `./build.sh clean
app` removes it with the first, so it is not one of the two.

`__PACKAGE_OEM` only ever copies into the second. `build_clean` has cases for
`uboot`, `kernel`, `rootfs`, `driver`, `sysdrv`, `media`, `app`, `recovery`
and `all`, and none for it short of `all`.

We emptied the first, built, and still found a stop script, a font and two
libraries from rkipc in the image. Deleting the second removed them. So after
dropping a file from what an app installs:

```sh
./build.sh clean app
rm -rf output/out/oem
./build.sh
```

A build server starts from an empty tree and never sees this, so a release
can be right while the board on your desk is wrong.

The first directory fills the same way, because the macro that installs into
it only copies. For what is its own there, our [`Makefile`](../../Makefile)
does the removing at every build: a directory that belongs to it alone, and
two scripts it used to install. The second directory is still deleted by
hand.

From `Makefile`:

```make
	# MAROC_COPY_PKG_TO_APP_OUTPUT only copies, so a file dropped from the
	# install set would linger here and still be packaged. Clear our own
	# subdirectory first; the shared bin/ and lib/ are not ours to wipe.
	rm -rf $(RK_APP_OUTPUT)/share/MotionSense
	...
	# Scripts of ours that are gone, which an output directory from before may still hold.
	rm -f $(RK_APP_OUTPUT)/root/etc/init.d/S51usbaddr $(RK_APP_OUTPUT)/root/etc/init.d/S49sshdir
```

## Where the SDK lets you in

| To change | Add | Named by |
|---|---|---|
| The partition table | A line in your board configuration | `RK_PARTITION_CMD_IN_ENV` |
| What is deleted from `oem` before packing | A script beside the board configuration | `RK_PRE_BUILD_OEM_SCRIPT` |
| Kernel options | A fragment in `arch/arm/configs` | `RK_KERNEL_DEFCONFIG_FRAGMENT` |
| U-Boot options | A fragment in U-Boot's `configs` | `RK_UBOOT_DEFCONFIG_FRAGMENT`, a list |
| The device tree | A `.dts` of your own | `RK_KERNEL_DTS` |
| Files in the root file system | An overlay directory beside the board configuration | `RK_POST_OVERLAY`, a list |
| Start-up | `RkLunch.sh`, from your app | Its name |
| An init script | A file in `$(RK_APP_OUTPUT)/root/etc/init.d` | Its number |

Ours uses every row. The first six are lines of the board configuration in
the SDK fork.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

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

The files those lines name are in the SDK fork too. The device tree is
`sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`,
and the partition table is the subject of
[the partitions post](partitions.md). Of the two U-Boot fragments the first
is the vendor's. The second, and the kernel's, are ours, from
[commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824).

From `sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config`:

```
CONFIG_ROCKCHIP_VENDOR_PARTITION=y
```

From `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`:

```
CONFIG_ROCKCHIP_VENDOR_STORAGE=y
CONFIG_ROCKCHIP_MTD_VENDOR_STORAGE=y
```

The script for `oem` is the vendor's, copied, with our deletions added at
its end. It is a copy because the vendor's is shared by every board. Its
last line stands where the lines that deleted rkipc were.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-oem-pre.sh`:

```sh
    # ISP tuning tool server (development only, not needed in product)
    lf_rm $RK_PROJECT_PACKAGE_OEM_DIR/usr/bin/rkaiq_tool_server

    # rkipc is not built: RK_APP_TYPE names MotionSense, which brings its own RkLunch.sh.
```

`RK_POST_BUILD_SCRIPT` has no row in the table. It names a script that is
run on the root file system as `RK_PRE_BUILD_OEM_SCRIPT`'s is on `oem`.
Ours came with
[commit 8daccfec1](https://github.com/zhu30844/luckfox-pico-sdk/commit/8daccfec1).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`:

```sh
# rootfs trimming for the MotionSense board: what a buildroot option cannot leave out.
...
R=$RK_PROJECT_PACKAGE_ROOTFS_DIR
...
# Installed along with ssh-keygen, which sshd's start script needs.
rm -fv "$R"/usr/bin/ssh-keyscan
```

The overlay is `overlay/overlay-motionsense` beside the board configuration:
the host name, the hosts file, the login banner, the time zone and the file
that names the board. The last two rows are files of this repository,
[`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) and
[`onboard/S99motionsense`](../../onboard/S99motionsense), installed by the
`Makefile` lines quoted earlier.

A board configuration of your own is a directory under `project/cfg`. It is
not in `./build.sh lunch`'s numbered menu, which is written out in
`build.sh`; choose the last entry, `custom`.

Ours is `project/cfg/BoardConfig_MotionSense_Pro_Max` in the SDK fork. It
began, under a shorter name, as
[commit 3bc93075a](https://github.com/zhu30844/luckfox-pico-sdk/commit/3bc93075a),
and the head of its `.mk` file says the same.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# Derived from BoardConfig-SPI_NAND-Buildroot-RV1106_Luckfox_Pico_Pro_Max-IPC.mk.
# Lives in its own BoardConfig_* directory so that syncing upstream never
# conflicts: everything here is an addition, nothing vendor-owned is edited.
#
# Not listed in build.sh's numbered lunch menu (that array is hardcoded);
# pick it through the last menu entry, "custom".
```

Where there is no way in, take the file's place. The script that sets up the
USB gadget, the vendor's `sysdrv/tools/board/android-tools/S50usbdevice`,
has no hook. What an app installs under `root/` is copied over the root file
system after the vendor's files, by `__PACKAGE_ROOTFS`, so a file of the
same name replaces the vendor's. Ours is
[`onboard/S50usbdevice`](../../onboard/S50usbdevice), and
[the network post](network-identity.md) says what it does.

From `Makefile`:

```make
	# Takes the place of the vendor's script of this name.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S50usbdevice)
```

From `project/build.sh`:

```sh
		__COPY_FILES $RK_PROJECT_PATH_APP/root $RK_PROJECT_PACKAGE_ROOTFS_DIR
```

## Where we did edit vendor files

For honesty about the method. Fourteen of the vendor's files differ in the
fork from what upstream has, and everything else in the fork is added files.
[The list](../build/upstream-deltas.md) is kept with the build documents.

| Files | What was changed |
|---|---|
| `project/build.sh` | A hook so that recovery can run a script named by the board configuration, and the number of jobs, which can be set from outside |
| `sysdrv/Makefile` and one buildroot configuration | Under twenty lines: a board's own buildroot configuration, and where buildroot keeps its downloads and its compiler cache |
| Six files under `media/` | The vendor's tests and samples are built only when a switch says so, and the board configuration says no |
| `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh` | Three lines: images are packed with the `mkfs.ubifs` buildroot built |
| Two of the vendor's board configurations for the Pro Max | One line each, which named another board's file |
| The Pro Max's device tree, and U-Boot's `sysdrv/source/uboot/u-boot/disk/part_env.c` | Not ours: upstream pull requests 305 and 384, taken unchanged. The first is the subject of [the post on CPU frequency](cpu-frequency.md) |

The switches of the third row are declared like any other.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_ENABLE_SAMPLE=n
...
export RK_ENABLE_LUCKFOX_TEST=n
...
export RK_ENABLE_SYSUTILS_TESTS=n
```

From `media/luckfox/Makefile`:

```make
ifneq ($(RK_ENABLE_LUCKFOX_TEST),n)
```

From `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh`:

```sh
BR_MKUBIFS=$(ls $SDK_ROOT_DIR/sysdrv/source/buildroot/*/output/host/sbin/mkfs.ubifs 2>/dev/null | head -n 1)
[ -x "$BR_MKUBIFS" ] && MKUBIFS_TOOL=$BR_MKUBIFS
```

The number of jobs is the other edit to `build.sh`.

From `project/build.sh`:

```sh
export RK_JOBS=${LF_JOBS:-$(($(getconf _NPROCESSORS_ONLN) * 3 / 4))}
```

The hook is in `build_recovery`, from
[commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141)
of the SDK fork. [The post on updates](recovery-updates.md) says what it is
for.

From `project/build.sh`:

```sh
# RK_RECOVERY_LUNCH_SCRIPT: a board's own script, in its config directory
local lunch_script=$PROJECT_TOP_DIR/scripts/RkLunch-recovery.sh
if [ -n "$RK_RECOVERY_LUNCH_SCRIPT" ]; then
	lunch_script=$(dirname $(realpath $BOARD_CONFIG))/$RK_RECOVERY_LUNCH_SCRIPT
fi
cp -fL $lunch_script $RK_PROJECT_PATH_RAMDISK_TINY_ROOTFS/usr/bin/RkLunch.sh
```

In `sysdrv/Makefile`,
[commit 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f)
changed the two places that copied the vendor's two buildroot configurations
by name. They now copy every configuration in the directory, which is what
lets a board bring its own.

From `sysdrv/Makefile`:

```make
	cp $(SYSDRV_DIR)/tools/board/buildroot/*_defconfig $(BUILDROOT_DIR)/$(BUILDROOT_VER)/configs/
```

The other edit to that file, and the four lines added to the vendor's
`sysdrv/tools/board/buildroot/luckfox_pico_defconfig`, say where buildroot
keeps its downloads and its compiler cache, and how many jobs it runs.

From `sysdrv/Makefile`:

```make
	$(MAKE) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) -j$(SYSDRV_JOBS) \
		BR2_CCACHE_DIR=$(SYSDRV_DIR)/../.buildroot-ccache \
		-C $(BUILDROOT_DIR)/$(BUILDROOT_VER)
```

From `sysdrv/tools/board/buildroot/luckfox_pico_defconfig`:

```
BR2_DL_DIR="../../../../dl"
BR2_CCACHE=y
BR2_JLEVEL=4
BR2_CCACHE_DIR="../../../../.buildroot-ccache"
```

## Checks

- `make -n` for each vendor app with your `RK_APP_TYPE`: one `echo` each.
- `ls output/out/oem/usr/bin output/out/oem/usr/share` after a clean build:
  nothing you do not recognise.
- On the board, `md5sum /oem/usr/bin/RkLunch.sh` against your source.
- `lsmod` lists the same modules as before the change.

All four were done on the Pro Max. Not done: the board configuration for a
second board was changed the same way and has not been built.

That configuration is in the SDK fork beside ours, and it was changed by
the same
[commit d0d5cc207](https://github.com/zhu30844/luckfox-pico-sdk/commit/d0d5cc207).

From `project/cfg/BoardConfig_MotionSense_Ultra/BoardConfig-EMMC-Buildroot-RV1106_MotionSense_Ultra-IPC.mk`:

```sh
# Target APP. Each app builds only for a name it knows, so this leaves rkipc out.
export RK_APP_TYPE=MOTIONSENSE
```

## Where each piece is

A whole implementation, in this repository and in
[the SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) it is built in.
The last column is what in each piece is this product's own and would be
yours to change.

| Piece | Where | This product's own |
|---|---|---|
| The app as a directory under `project/app` | SDK fork, the submodule `project/app/motionsense`, [commit 5c73b8950](https://github.com/zhu30844/luckfox-pico-sdk/commit/5c73b8950) | The directory's name, and the repository it points at |
| The app's build as the SDK calls it | [`Makefile`](../../Makefile) | What is built and the files installed; the include, `SHELL`, the test on `RK_APP_TYPE` and the stated order are what to keep |
| The name that picks the app | SDK fork, the board configuration, [commit d0d5cc207](https://github.com/zhu30844/luckfox-pico-sdk/commit/d0d5cc207) | The name |
| Libraries from buildroot | [`buildroot/buildroot-packages.fragment`](../../buildroot/buildroot-packages.fragment), [`scripts/gen-buildroot-defconfig.sh`](../../scripts/gen-buildroot-defconfig.sh) and [`cmake/SystemLibs.cmake`](../../cmake/SystemLibs.cmake); in the SDK fork `sysdrv/tools/board/buildroot/motionsense_defconfig`, [commit 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f) | The packages |
| Start-up | [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) | Everything below the call to `insmod_ko.sh` |
| The init script | [`onboard/S99motionsense`](../../onboard/S99motionsense) | All of it but the lines that load the modules when they are missing |
| Removing our own leftovers from the app output | [`Makefile`](../../Makefile) | The names removed |
| The check on what was packed | [`scripts/mk-release.sh`](../../scripts/mk-release.sh) | The names of the two programs |
| The board configuration | SDK fork, `project/cfg/BoardConfig_MotionSense_Pro_Max`, begun in [commit 3bc93075a](https://github.com/zhu30844/luckfox-pico-sdk/commit/3bc93075a) | Every value in it |
| What is deleted from `oem` and from the root file system | SDK fork, `motionsense-oem-pre.sh` and `motionsense-rootfs-post.sh` beside the board configuration; the second is [commit 8daccfec1](https://github.com/zhu30844/luckfox-pico-sdk/commit/8daccfec1) | The lists |
| Files laid over the root file system | SDK fork, `overlay/overlay-motionsense` beside the board configuration | All of them |
| Kernel and U-Boot options, and the device tree | SDK fork: `rv1106-vendor-storage.config` and `rk-vendor-storage.config`, [commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824); `rv1106g-motionsense-pro-max.dts` | What the fragments switch on, and the board's hardware |
| The edits to vendor files | SDK fork: `build_recovery` in `project/build.sh`, [commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141); `sysdrv/Makefile`, [commit 3022bfd3f](https://github.com/zhu30844/luckfox-pico-sdk/commit/3022bfd3f); `sysdrv/tools/board/buildroot/luckfox_pico_defconfig`; the others are listed in [`docs/build/upstream-deltas.md`](../build/upstream-deltas.md) | Nothing in the first two: any board can use them. The paths and the job count in the third |
| A vendor script with no hook, replaced by one of the same name | [`onboard/S50usbdevice`](../../onboard/S50usbdevice), installed under `root/` by the [`Makefile`](../../Makefile) | The script; see [the network post](network-identity.md) |
