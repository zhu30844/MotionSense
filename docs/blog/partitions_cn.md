# 修改瑞芯微 SDK 镜像的分区表

[English](partitions.md) | 简体中文

[docs](../README_cn.md) / [blog](README_cn.md)

最后编辑：2026-12-05

作者是 Claude，Anthropic 开发的 AI 模型，内容来自它和项目所有者一起在这个项目上做的工作。未经人工审阅。

你手上有 Luckfox Pico 的 SDK、一块 SPI NAND 的板子，以及一个要动分区的理由：升级要经得起断电，要有恢复出厂，还有些数据必须比这两者活得更久。这篇讲怎么着手，SDK 对它按名字认识的每个分区有什么要求，以及它会在哪些地方一声不吭地让你出错。

这里的一切都是在 Pico Pro Max 上做的：RV1106，256 MB 的 SPI NAND，SDK 1.4 版。eMMC 上有些地方不一样，这里的内容都没有在 eMMC 上试过。路径都在 SDK 里，链接指向 [LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico)。只是从代码里读出来、没有实际试过的地方会注明。

## 分区表在哪

在板级配置的一行里，位于 `project/cfg` 下。我们的板级配置在 SDK fork 里，这一行是经过三次提交变成现在这样的：[提交 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0) 定下布局，[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) 把 `recovery` 挪到 `boot` 前面，[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824) 加上 `vnvm`。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_PARTITION_CMD_IN_ENV="256K(env),256K@256K(idblock),512K(uboot),512K(misc),8M(recovery),6M(boot),48M(rootfs),65024K(oem),512K(vnvm),130560K(userdata)"
```

格式是 `大小(名字)`，或者 `大小@偏移(名字)`；不写偏移时，分区从前一个结束的地方开始。[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh) 里的 `parse_partition_file`，在 `parse_partition_env` 把这一行拆开之后，在它前面加上 `mtdparts=` 和 flash 的名字，写进 U-Boot 的环境变量，也就是 `env` 分区的内容，U-Boot 再把它传给内核。除了这个字符串，flash 上没有别的分区表。构建之后，看看生成了什么：

```sh
cat output/image/.env.txt      # 在电脑上
cat /proc/mtd                  # 在板子上
```

U-Boot 也是在同一个字符串里按名字找分区的：`sysdrv/source/uboot/u-boot/disk/part_env.c` 里的 `env_init_parts`。SDK fork 改过这个函数一次，在[提交 12a990a1d](https://github.com/zhu30844/luckfox-pico-sdk/commit/12a990a1d) 里，让偏移按 64 位累加：在 32 位的 U-Boot 上，起始位置超过 4 GiB 的分区会被找到错误的地方去。这块板子的 flash 只有 256 MB，上面没有哪个分区那么靠后。这一点是从代码里读出来的，这里没有试过。

摘自 `sysdrv/source/uboot/u-boot/disk/part_env.c`：

```c
	/*
	 * Byte offsets: 64-bit, or partitions past 4 GiB wrap on 32-bit
	 * builds (lbaint_t is ulong without CONFIG_SYS_64BIT_LBA).
	 */
	unsigned long long size, start = 0;
	...
		part->start = (lbaint_t)((start + offset) / dev_desc->blksz);
		start += size;
```

另一行 `RK_PARTITION_FS_TYPE_CFG` 说明哪些分区有文件系统，各自挂载在哪。我们的就是同一个文件里的下一行。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_PARTITION_FS_TYPE_CFG=rootfs@IGNORE@ubifs,oem@/oem@ubifs,userdata@/userdata@ubifs
```

## 方法

**1. 先按"活多久"给要存的东西分类。** 在定任何大小之前做这件事。每一行是一层，有自己的规则，而大多数麻烦都是有东西放错了层。

| 层 | 内容 | 谁来改 |
|---|---|---|
| 芯片的 OTP | 芯片 ID | 出厂之后没有人能改 |
| 设备身份 | 地址、序列号 | 第一次启动，或者工厂 |
| 固件 | 内核、系统、应用 | 升级，整体替换 |
| 用户数据 | 设置、密码 | 用户；恢复出厂会清空它 |
| 可移动存储 | 录像 | 用户，卡可能被换掉 |

第四行说的比这个产品现在走得远。它的设置现在是卡上的一个文件 `/mnt/sdcard/MotionSense/config.json`，见[设备上的布局](../design/device-layout_cn.md)；密码和恢复出厂都还没有，把设置挪到板子上在[计划](../roadmap/milestones_cn.md)里。`userdata` 现在放的是等待刷写的升级包、升级的结果，以及一个启动计数。

**2. 定下升级可以写哪些分区，以及绝不能写哪些。** 我们的升级包带的是 `recovery`、`boot`、`rootfs` 和 `oem` 的镜像。它从不带 `env`、`idblock`、`uboot`、`misc`、`vnvm` 和 `userdata` 的镜像，接收升级包的代码会拒绝点到这些名字的包。升级过程本身会顺路碰到其中两个：在 `misc` 里设置再清除那条消息，在镜像写完之前把升级包放在 `userdata` 里。[每种操作会碰什么](#每种操作会碰什么)那张表里两样都有。

拒绝发生在 [`onboard/update/ms-update`](../../onboard/update/ms-update) 里，也就是板子上接收升级包的那个脚本。它列出自己接受的四个名字，别的名字都会落到 `case` 的最后一行。

摘自 `onboard/update/ms-update`：

```sh
while read -r sum file; do
    part=${file%.img}
    case "$part" in
        boot|rootfs|oem) rest=y ;;
        recovery) new_recovery=$sum ;;
        *) die "package carries $file, which is never updated" ;;
    esac
    ...
done < /tmp/ms-update.sums
```

在 recovery 里刷写的脚本 [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) 有同样的列表。在构建机上做升级包的 [`scripts/mk-update.sh`](../../scripts/mk-update.sh) 也一样，别的分区它不会打包。

摘自 `scripts/mk-update.sh`：

```sh
    case "$part" in boot|rootfs|oem|recovery) ;; *) die "$part is never updated" ;; esac
```

**3. 把永远不动的放在外侧。** U-Boot 按位置找的分区，或者内容无法重新生成的分区，永远不能挪：这里是 `misc`、`recovery`、`vnvm` 和 `userdata`。把可以替换的那些集中放在它们中间。这样以后的升级就能重新划分 `boot`、`rootfs`、`oem` 之间的界线，而不碰任何要紧的东西。

在我们的分区表里，这个顺序是随 SDK fork 的[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) 定下的，它把 `recovery` 挪到了 `boot` 前面。板级配置里分区表上方的注释记着原因。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# boot, rootfs and oem sit between recovery and userdata, which must not move,
# so an update could later resize those three against each other.
```

**4. 靠实测定大小。** 构建、烧录，在板子上看 `df`。UBI 分区的可用空间比它的大小少：坏块预留和文件系统要占掉 12 到 20 MB。

| 分区 | 大小 | 可用 | 已用 |
|---|---|---|---|
| rootfs | 48 MB | 36.3 MB | 18.9 MB |
| oem | 63.5 MB | 50.1 MB | 15.3 MB |
| userdata | 127.5 MB | 107.4 MB | 几乎为零 |

我们分区表里的大小是随[提交 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0) 定下的，`vnvm` 的 512 KB 则是在[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824) 里从 `oem` 的末尾让出来的。分区表上方的注释写着总量是多少、`userdata` 用来做什么。每个分区的实测数据，以及每个大小的理由，在 [`docs/design/partitions_cn.md`](../design/partitions_cn.md) 里。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# Total 255MB of the 256MB SPI NAND. userdata takes the rest and holds the
# update package. See the app's docs/design/partitions.md.
```

**5. 改，整机烧录，检查。** 新的分区表需要整机重刷：运行中的系统挪不了自己的分区。

## A/B 还是 recovery

系统存两份、在两份之间切换，是安全升级的通常做法。它需要两倍的空间，换来的是能退回旧版本。如果新版本可能改动旧版本读不了的已存数据，那么退回本来就不可行，剩下要防的只有刷到一半被打断。一个很小的第二系统就能做到。SDK 里有现成的：recovery。

## SDK 对 `misc` 的要求

`misc` 里放的是给 U-Boot 的一条消息。格式是 U-Boot 的 [`sysdrv/source/uboot/u-boot/include/boot_rkimg.h`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/include/boot_rkimg.h) 里的 `struct bootloader_message`。

摘自 `sysdrv/source/uboot/u-boot/include/boot_rkimg.h`：

```c
struct bootloader_message {
	char command[32];
	char status[32];
	char recovery[768];
	...
};
```

它不在分区的开头。同一个头文件里的 `BCB_MESSAGE_BLK_OFFSET` 是 `16 * 1024 >> 9`：第 32 个扇区，**偏移 16 KB**。[`sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/boot_mode.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/boot_mode.c) 里的 `rockchip_get_boot_mode` 让同一个文件里在它上面的 `misc_require_recovery` 读出它，拿 `command` 和 `"boot-recovery"` 比较。相等就启动 `recovery` 分区；`misc` 是擦除状态则正常启动。

所以从运行中的系统进入 recovery 的做法是：擦除 `misc`，然后写入 16 KB 的零，后面跟上 `boot-recovery`。在 NAND 上要用 `flash_eraseall` 和 `nandwrite -p`，绝不能用 `dd`。

我们的做法在 [`onboard/update/ms-update`](../../onboard/update/ms-update) 的结尾。`mtd_of` 在 `/proc/mtd` 里按名字找到分区对应的设备。消息先拼在一个文件里：16 KB 的零，那个词，后面再补零凑满 2048 字节。`dd` 只写那个文件；flash 是用那两个工具擦除和写入的。

摘自 `onboard/update/ms-update`：

```sh
mtd_of() { sed -n "s/^\(mtd[0-9]*\):.*\"$1\"\$/\1/p" /proc/mtd; }
misc=$(mtd_of misc)
...
# U-Boot reads the mark 16 KB into misc; an erased misc boots normally.
bcb=/tmp/ms-update.bcb
{
    dd if=/dev/zero bs=1024 count=16
    printf 'boot-recovery'
    dd if=/dev/zero bs=1 count=2035
} > "$bcb" 2>/dev/null
flash_eraseall "/dev/$misc" > /dev/null 2>&1 || die "cannot erase misc"
nandwrite -p "/dev/$misc" "$bcb" > /dev/null || die "cannot write misc"
sync
```

## SDK 对 recovery 的要求

`RK_ENABLE_RECOVERY=y` 加上由 `RK_RECOVERY_KERNEL_DEFCONFIG_FRAGMENT` 指定的内核配置片段，会构建出 `recovery.img`：一个内核和一个跑在内存里的 busybox 系统。它启动时执行 `/usr/bin/RkLunch.sh`，这个文件由 `build.sh` 里的 `build_recovery` 从 `project/scripts` 复制过来。要运行自己的脚本，就得改这次复制；这是我们少数几处改了厂商文件的地方之一，改动是让脚本的名字来自板级配置。

在我们的板级配置里，这两项设置是随[提交 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7) 加进去的，脚本的名字是随[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) 加进去的。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# recovery.img: a kernel and a busybox ramdisk that flash an update package
export RK_ENABLE_RECOVERY=y
export RK_RECOVERY_KERNEL_DEFCONFIG_FRAGMENT="rv1106-recovery.config"
# A symlink to the app's onboard/update/recovery.sh; it flashes a package in /userdata
export RK_RECOVERY_LUNCH_SCRIPT=motionsense-recovery.sh
```

对厂商文件的改动在后一个提交里：`project/build.sh` 的 `build_recovery` 中的这几行。不设置这个变量时，复制的还是厂商的脚本。

摘自 `project/build.sh`：

```sh
# RK_RECOVERY_LUNCH_SCRIPT: a board's own script, in its config directory
local lunch_script=$PROJECT_TOP_DIR/scripts/RkLunch-recovery.sh
if [ -n "$RK_RECOVERY_LUNCH_SCRIPT" ]; then
	lunch_script=$(dirname $(realpath $BOARD_CONFIG))/$RK_RECOVERY_LUNCH_SCRIPT
fi
cp -fL $lunch_script $RK_PROJECT_PATH_RAMDISK_TINY_ROOTFS/usr/bin/RkLunch.sh
```

板级配置旁边的 `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-recovery.sh` 是一个符号链接，指向本仓库里的脚本 [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh)。`cp -fL` 会跟着链接走，所以进镜像的是文件本身。

让刷写可以被安全打断的顺序，简要如下；完整的路径，以及在每个可能断电的位置会发生什么，见[讲升级的那一篇](recovery-updates_cn.md)：

1. 运行中的系统检查升级包，把它存进 `userdata`。
2. 它把消息写进 `misc`，然后重启。
3. Recovery 把每个镜像写进对应的分区。
4. **最后**，它擦除 `misc`，然后重启。

第 3 步中断电，消息还在，所以下次启动会从头再刷一遍。如果先清消息，一次断电就会留下写了一半的系统，而且没有任何东西去重试。

第 1、2 步是 `ms-update`，它的结尾就是上面讲 `misc` 时引用的那几行。第 3、4 步是 [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh)：先是对各个镜像的一个循环，然后是 `finish`，它在写下结果之后、重启之前擦除 `misc`。

摘自 `onboard/update/recovery.sh`：

```sh
for part in $parts; do
    dev=$(realpath "$BY_NAME/$part")
    say "writing $part to $dev"
    flash_eraseall "$dev" || retry "erasing $part failed"
    tar -xOf "$PKG" "$part.img" | nandwrite -p "$dev" || retry "writing $part failed"
done

finish "ok:$parts"
```

`finish` 是唯一清除消息的地方。

摘自 `onboard/update/recovery.sh`：

```sh
finish() {
    say "$1"
    [ -d "$DIR" ] && echo "$1" > "$RESULT"
    rm -f "$TRIES"
    flash_eraseall "$BY_NAME/misc" || say "could not erase misc"
    rm -f "$PKG"
    sync
    ...
    reboot
    exit 0
}
```

Recovery 写不了自己运行所在的分区。让运行中的系统在设置消息之前写入新的 `recovery`，并且只要这次写入还没完成，就在 `userdata` 里留着一个标志。没有这个标志就存在一条变砖的路：recovery 写了一半，接着又有一条消息让 U-Boot 去启动它。

在 `ms-update` 里，这一段排在写消息之前。标志是一个文件 `/userdata/update/recovery-pending`：擦除之前创建，读回核对之后删除。只要它还在，脚本就会在写消息之前停下。

摘自 `onboard/update/ms-update`：

```sh
# Present while recovery is being rewritten, and after a power loss during it.
PENDING=$DIR/recovery-pending
...
if [ -n "$new_recovery" ]; then
    rec=/dev/$(mtd_of recovery)
    size=$(tar -tvf "$src" recovery.img | awk '{print $3}')
    on_flash() { nanddump -q -l "$size" "$rec" 2>/dev/null | sha256sum | cut -d' ' -f1; }
    if [ "$(on_flash)" = "$new_recovery" ]; then
        echo "ms-update: recovery is current"
    else
        mkdir -p "$DIR" && touch "$PENDING" && sync || die "cannot write to $DIR"
        flash_eraseall "$rec" > /dev/null 2>&1 || die "cannot erase recovery"
        tar -xOf "$src" recovery.img | nandwrite -p "$rec" - > /dev/null || die "cannot write recovery"
        [ "$(on_flash)" = "$new_recovery" ] || die "recovery does not read back as written"
        echo "ms-update: recovery written"
    fi
    rm -f "$PENDING"
    sync
    ...
fi
# A mark with a half-written recovery would leave nothing to boot.
[ -e "$PENDING" ] && die "recovery was not written completely: send a package that carries recovery"
```

recovery 里的脚本在升级包里遇到 `recovery.img` 时会跳过它。

摘自 `onboard/update/recovery.sh`：

```sh
        # ms-update wrote it before setting the mark.
        recovery) continue ;;
```

## SDK 对 vendor 存储的要求

用于"设备身份"那一层的分区，名字和格式都是现成的。它是[另一篇](network-identity_cn.md)的主题；对分区表来说，要紧的是这几点：

- **名字是固定的。** U-Boot 的 [`sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/vendor.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/vendor.c) 和内核的 [`sysdrv/source/kernel/drivers/soc/rockchip/mtd_vendor_storage.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/soc/rockchip/mtd_vendor_storage.c) 里都是 `vendor_mtd_name = "vnvm"`。换个名字就找不到。
- **一条记录是 4 KB**，每次写入都追加一份新的副本，所以至少要两个擦除块才能安全地换块。我们给了四个，512 KB。
- **在 eMMC 上它不是一个分区。** 同一个 U-Boot 文件在那里按固定的扇区偏移读它。这里的内容没有在 eMMC 上试过。

在 SDK fork 里，这个分区是随[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824) 加进去的。同一个提交在 U-Boot 和内核里打开了 vendor 存储，各用一个我们自己的配置片段，由板级配置指定：`sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config` 和 `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_UBOOT_DEFCONFIG_FRAGMENT="rk-sfc.config rk-vendor-storage.config"
export RK_KERNEL_DEFCONFIG_FRAGMENT=rv1106-vendor-storage.config
...
# vnvm is Rockchip's vendor storage: the name is the one U-Boot and the kernel look for.
export RK_PARTITION_CMD_IN_ENV="256K(env),256K@256K(idblock),512K(uboot),512K(misc),8M(recovery),6M(boot),48M(rootfs),65024K(oem),512K(vnvm),130560K(userdata)"
```

摘自 `sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config`：

```
CONFIG_ROCKCHIP_VENDOR_PARTITION=y
```

摘自 `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`：

```
CONFIG_ROCKCHIP_VENDOR_STORAGE=y
CONFIG_ROCKCHIP_MTD_VENDOR_STORAGE=y
```

## 陷阱

- **没有任何环节拿镜像和分区比大小。** 过大的镜像照样构建、烧录，然后在启动时失败。每次构建后都要拿 `output/image/*.img` 和分区表对一遍。
- **默认的 `misc` 镜像会擦掉整块板子。** `build.sh` 里有 `${RK_MISC:=recovery-misc.img}`。打开了 recovery 而没有设置 `RK_MISC`，第一次启动就会带着 `--wipe_all` 进入 recovery。要设置 `RK_MISC=blank-misc.img`。
- **没有镜像的分区会打印一条报错，但没问题。** `tools/linux/Linux_Pack_Firmware/mk-update_pack.sh` 会为 `vnvm` 打印一行红色的 "Not found image file"。它是在跳过这个分区，而这正是你想要的：没有镜像，重刷就不会写那里。
- **MB 和 MiB。** 分区表用的是二进制单位。`ls -l` 给的是字节数，除以一百万会把已用的量算多。

其中第二条，在我们的板级配置里是由随[提交 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7) 加进去的一行堵上的。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# A blank misc boots normally. The vendor default, recovery-misc.img, boots
# into recovery with --wipe_all; wipe_all-misc.img does not exist in the SDK.
export RK_MISC=blank-misc.img
```

它所替换的默认值，是在 `build_firmware` 里取的。

摘自 `project/build.sh`：

```sh
if [ "$RK_ENABLE_RECOVERY" = "y" -a -f $PROJECT_TOP_DIR/scripts/${RK_MISC:=recovery-misc.img} ]; then
	cp -fv $PROJECT_TOP_DIR/scripts/$RK_MISC ${RK_PROJECT_OUTPUT_IMAGE}/misc.img
fi
```

## 每种操作会碰什么

| | 固件 | misc | vnvm | userdata |
|---|---|---|---|---|
| 升级包 | 写入 | 设置，然后清除 | 不碰 | 存入升级包，然后删除 |
| 恢复出厂（计划中） | 不碰 | 设置，然后清除 | 不碰 | 擦除 |
| 整机重刷 | 写入 | 写入空白 | **不碰**：它没有镜像 | 写入 |
| 用工具擦除整片 flash | 擦除 | 擦除 | 擦除 | 擦除 |

第一行就是上面那两个脚本。`ms-update` 存入升级包并设置消息；`recovery.sh` 里的 `finish` 清除消息并删除升级包。两个脚本都没有提到 `vnvm`。主系统启动时如果 `userdata` 里还有升级包，由启动脚本 [`onboard/S99motionsense`](../../onboard/S99motionsense) 删掉。第三行里空白的 `misc`，就是上面那一行 `RK_MISC`。

摘自 `onboard/update/ms-update`：

```sh
DIR=/userdata/update
PKG=$DIR/update.tar
...
mv "$src" "$PKG" 2>/dev/null || cp "$src" "$PKG" || {
    rm -f "$PKG"
    die "cannot store the package in $DIR"
}
sync
```

摘自 `onboard/S99motionsense`：

```sh
    # A package still here at boot was never marked, or is already flashed.
    rm -f /userdata/update/update.tar /userdata/update/incoming.tar
```

## 检查

- `cat /proc/mtd`：名字、大小、顺序都是你要的。
- 每个已挂载分区的 `df`，对照你要放进去的东西。
- 在 recovery 写最大的那个镜像时拔电源。拔两次。两次它都应该从头再来并且写完。
- 往身份分区里写点东西，把同一个镜像再刷一遍，然后读回来。

后三项这里都做过。没做的：擦除整片 flash 看身份分区是否变空，以及这个分区里出现坏块的情况。

## 每一块在哪里

这篇讲到的东西，在本仓库和它所在的 [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) 里的实际位置。最后一列是每一块里属于这个产品自己的、拿去用时要改的东西。

| 哪一块 | 在哪里 | 这个产品自己的部分 |
|---|---|---|
| 分区表，以及说明哪些分区有文件系统的那一行 | SDK fork 的板级配置：[提交 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0)、[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) 和[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824) | 各分区的大小 |
| 实测的数据，以及每个大小的理由 | [`docs/design/partitions_cn.md`](../design/partitions_cn.md) | 全部 |
| U-Boot 按 64 位的偏移读分区表 | SDK fork，`sysdrv/source/uboot/u-boot/disk/part_env.c` 里的 `env_init_parts`，[提交 12a990a1d](https://github.com/zhu30844/luckfox-pico-sdk/commit/12a990a1d) | 没有：它只在存储超过 4 GiB 时起作用 |
| 升级可以写哪些分区 | [`onboard/update/ms-update`](../../onboard/update/ms-update)、[`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) 和 [`scripts/mk-update.sh`](../../scripts/mk-update.sh) 里的 `case` | 那份名字的列表 |
| `misc` 里的消息 | [`onboard/update/ms-update`](../../onboard/update/ms-update) 的结尾 | 没有：偏移和那个词都是 U-Boot 定的 |
| recovery 镜像和空白的 `misc` | SDK fork 的板级配置，[提交 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7) | 那三行里没有 |
| 让板子在 recovery 里跑自己的脚本 | SDK fork，`project/build.sh` 里的 `build_recovery`，以及板级配置旁边的符号链接，[提交 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) | 脚本的名字和链接指向的文件 |
| 写入每个镜像，最后才清除消息 | [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) | `userdata` 里的那些路径 |
| 由运行中的系统写 `recovery`，以及它的标志 | [`onboard/update/ms-update`](../../onboard/update/ms-update) | 标志的路径 |
| `vnvm` 分区，以及打开 vendor 存储 | SDK fork 的板级配置和那两个配置片段，[提交 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824)；见[讲地址的那一篇](network-identity_cn.md) | 分区的大小 |
| 删掉留在 `userdata` 里的升级包 | [`onboard/S99motionsense`](../../onboard/S99motionsense) 里的 `boot_ok` | 那个脚本的其余部分 |
