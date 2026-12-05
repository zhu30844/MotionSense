# Changing the partition table of a Rockchip SDK image

English | [简体中文](partitions_cn.md)

[docs](../README.md) / [blog](README.md)

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from work it did on this
project with its owner. Not reviewed by a person.

You have the Luckfox Pico SDK, a board with SPI NAND, and a reason to move
the partitions: an update that survives a power cut, a factory reset, data
that must outlive both. This is how to go about it, what the SDK expects in
each partition it knows by name, and where it will let you get it wrong
without a word.

Everything here was done on a Pico Pro Max: RV1106, 256 MB of SPI NAND,
version 1.4 of the SDK. Nothing here was tried on eMMC, where some of it
works differently. Paths are in the SDK, linked to
[LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico). What
was only read from code and not tried says so.

## Where the table lives

In one line of the board configuration, under `project/cfg`. Ours is in the
SDK fork, and the line came to what it is in three commits: the layout in
[commit 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0),
`recovery` in front of `boot` in
[commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141),
and `vnvm` in
[commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_PARTITION_CMD_IN_ENV="256K(env),256K@256K(idblock),512K(uboot),512K(misc),8M(recovery),6M(boot),48M(rootfs),65024K(oem),512K(vnvm),130560K(userdata)"
```

`size(name)`, or `size@offset(name)`; without an offset a partition starts
where the one before it ends. `parse_partition_file` in
[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh),
after `parse_partition_env` has taken the line apart, puts `mtdparts=` and
the name of the flash in front of it and writes that to U-Boot's
environment, which is the `env` partition, and U-Boot passes it to the
kernel. There is no partition
table on the flash other than that string. After a build, read what was
made:

```sh
cat output/image/.env.txt      # on the PC
cat /proc/mtd                  # on the board
```

U-Boot finds a partition by its name in the same string: `env_init_parts` in
`sysdrv/source/uboot/u-boot/disk/part_env.c`. The SDK fork changed that
function once, in
[commit 12a990a1d](https://github.com/zhu30844/luckfox-pico-sdk/commit/12a990a1d),
to add up the offsets in 64 bits: on a 32-bit U-Boot a partition that began
more than 4 GiB in was looked for in the wrong place. This board's flash is
256 MB, so nothing on it is that far in. This is read from the code and was
not tried here.

From `sysdrv/source/uboot/u-boot/disk/part_env.c`:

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

A second line, `RK_PARTITION_FS_TYPE_CFG`, says which partitions hold a file
system and where each is mounted. Ours is the next line of the same file.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_PARTITION_FS_TYPE_CFG=rootfs@IGNORE@ubifs,oem@/oem@ubifs,userdata@/userdata@ubifs
```

## Method

**1. Sort what you store by how long it lives.** Do this before choosing any
size. Each row is a layer with its own rules, and most trouble is something
kept in the wrong one.

| Layer | Holds | Changed by |
|---|---|---|
| The chip's OTP | The chip's ID | Nobody, after the factory |
| Device identity | Addresses, serial number | The first boot, or a factory |
| Firmware | Kernel, system, application | An update, as a whole |
| User data | Settings, password | The user; a factory reset empties it |
| Removable storage | Recordings | The user, who may swap it |

The fourth row is ahead of this product. Its settings are today a file on
the card, `/mnt/sdcard/MotionSense/config.json`, as
[the layout of a device](../design/device-layout.md) lists; it has no
password and no factory reset yet, and moving the settings onto the board is
in [the plan](../roadmap/milestones.md). What `userdata` holds today is the
update package while it waits, the update's result, and a count of boots.

**2. Decide what an update may write, and what it must never write.** An
update package of ours carries images for `recovery`, `boot`, `rootfs` and
`oem`. It never carries one for `env`, `idblock`, `uboot`, `misc`, `vnvm` or
`userdata`, and the code that takes a package refuses one that names them.
The update does touch two of those on its way: it sets and clears the
message in `misc`, and it keeps the package in `userdata` until the images
are written. The table under
[What each operation touches](#what-each-operation-touches) has both.

The refusal is in
[`onboard/update/ms-update`](../../onboard/update/ms-update), the script on
the board that takes a package. It lists the four names it accepts, and any
other falls into the last line of the `case`.

From `onboard/update/ms-update`:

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

The script that flashes in recovery,
[`onboard/update/recovery.sh`](../../onboard/update/recovery.sh), has the
same list. So has [`scripts/mk-update.sh`](../../scripts/mk-update.sh), which
makes the package on the build machine and will not pack anything else.

From `scripts/mk-update.sh`:

```sh
    case "$part" in boot|rootfs|oem|recovery) ;; *) die "$part is never updated" ;; esac
```

**3. Put what never moves on the outside.** A partition that U-Boot finds by
position, or whose contents cannot be made again, can never move: here
`misc`, `recovery`, `vnvm` and `userdata`. Keep the replaceable ones together
between them. A later update can then redraw the lines among `boot`, `rootfs`
and `oem` without touching anything that matters.

In our table this order came with
[commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141)
of the SDK fork, which moved `recovery` in front of `boot`. The comment above
the table in the board configuration keeps the reason.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# boot, rootfs and oem sit between recovery and userdata, which must not move,
# so an update could later resize those three against each other.
```

**4. Size by measuring.** Build, flash, and read `df` on the board. A UBI
partition gives less than its size: the bad-block reserve and the file system
take 12 to 20 MB.

| Partition | Size | Usable | Used |
|---|---|---|---|
| rootfs | 48 MB | 36.3 MB | 18.9 MB |
| oem | 63.5 MB | 50.1 MB | 15.3 MB |
| userdata | 127.5 MB | 107.4 MB | almost nothing |

The sizes in our table came with
[commit 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0),
and `vnvm` took its 512 KB from the end of `oem` in
[commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824).
The comment above the table says what the total is and what `userdata` is
for. What was measured for every partition, and the reason for each size,
are in [`docs/design/partitions.md`](../design/partitions.md).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# Total 255MB of the 256MB SPI NAND. userdata takes the rest and holds the
# update package. See the app's docs/design/partitions.md.
```

**5. Change, flash the whole image, check.** A new table needs a whole
reflash: the running system cannot move its own partitions.

## A/B or recovery

Two copies of the system and a switch between them is the usual way to
update safely. It needs twice the space, and what it buys is going back to
the old version. If a new version can change stored data that the old one
cannot read, going back is not on offer anyway, and all that is left to
guard against is a flash interrupted half way. One small second system does
that. The SDK has it: recovery.

## What the SDK expects in `misc`

`misc` carries a message to U-Boot. The format is `struct bootloader_message`
in U-Boot's
[`sysdrv/source/uboot/u-boot/include/boot_rkimg.h`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/include/boot_rkimg.h).

From `sysdrv/source/uboot/u-boot/include/boot_rkimg.h`:

```c
struct bootloader_message {
	char command[32];
	char status[32];
	char recovery[768];
	...
};
```

It is not at the start of the partition. `BCB_MESSAGE_BLK_OFFSET` in the same
header is `16 * 1024 >> 9`: sector 32, **16 KB in**. `rockchip_get_boot_mode`
in
[`sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/boot_mode.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/boot_mode.c)
has `misc_require_recovery`, above it in the file, read it and compare
`command` with `"boot-recovery"`. A match boots the
`recovery` partition; an erased `misc` boots normally.

So entering recovery from a running system is: erase `misc`, then write 16 KB
of zeros followed by `boot-recovery`. On NAND that is `flash_eraseall` and
`nandwrite -p`, never `dd`.

Ours does it at the end of
[`onboard/update/ms-update`](../../onboard/update/ms-update). `mtd_of` finds
the partition's device by its name in `/proc/mtd`. The message is put
together in a file first: 16 KB of zeros, the word, and zeros after it to
make 2048 bytes. `dd` writes to that file only; the flash is erased and
written with the two tools.

From `onboard/update/ms-update`:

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

## What the SDK expects of recovery

`RK_ENABLE_RECOVERY=y` and a kernel fragment named by
`RK_RECOVERY_KERNEL_DEFCONFIG_FRAGMENT` build `recovery.img`: a kernel and a
busybox system in RAM. Its start-up runs `/usr/bin/RkLunch.sh`, which
`build_recovery` in `build.sh` copies from `project/scripts`. To run your
own, that copy has to be changed; it is one of the few places where we edited
a vendor file, to take the script's name from the board configuration.

In our board configuration the two settings came with
[commit 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7),
and the script's name with
[commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# recovery.img: a kernel and a busybox ramdisk that flash an update package
export RK_ENABLE_RECOVERY=y
export RK_RECOVERY_KERNEL_DEFCONFIG_FRAGMENT="rv1106-recovery.config"
# A symlink to the app's onboard/update/recovery.sh; it flashes a package in /userdata
export RK_RECOVERY_LUNCH_SCRIPT=motionsense-recovery.sh
```

The edit to the vendor file is in the second of those commits: these lines
of `build_recovery` in `project/build.sh`. With the variable unset, the
vendor's script is copied as before.

From `project/build.sh`:

```sh
# RK_RECOVERY_LUNCH_SCRIPT: a board's own script, in its config directory
local lunch_script=$PROJECT_TOP_DIR/scripts/RkLunch-recovery.sh
if [ -n "$RK_RECOVERY_LUNCH_SCRIPT" ]; then
	lunch_script=$(dirname $(realpath $BOARD_CONFIG))/$RK_RECOVERY_LUNCH_SCRIPT
fi
cp -fL $lunch_script $RK_PROJECT_PATH_RAMDISK_TINY_ROOTFS/usr/bin/RkLunch.sh
```

`project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-recovery.sh`, beside
the board configuration, is a symbolic link to the script in this
repository, [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh).
`cp -fL` follows the link, so the image gets the file.

The order that makes a flash safe to interrupt, in short; the whole path,
with what happens at each point where power can be lost, is in
[the post on updates](recovery-updates.md):

1. The running system checks the package and stores it in `userdata`.
2. It writes the message into `misc` and reboots.
3. Recovery writes each image to its partition.
4. **Last**, it erases `misc`, and reboots.

Power lost during step 3 leaves the message in place, so the next boot starts
the flash again from the top. Clear the message first and a cut leaves a
half-written system and nothing to retry it.

Steps 1 and 2 are `ms-update`, which ends with the lines quoted above for
`misc`. Steps 3 and 4 are
[`onboard/update/recovery.sh`](../../onboard/update/recovery.sh): a loop over
the images, and then `finish`, which erases `misc` after the result is
written down and before the reboot.

From `onboard/update/recovery.sh`:

```sh
for part in $parts; do
    dev=$(realpath "$BY_NAME/$part")
    say "writing $part to $dev"
    flash_eraseall "$dev" || retry "erasing $part failed"
    tar -xOf "$PKG" "$part.img" | nandwrite -p "$dev" || retry "writing $part failed"
done

finish "ok:$parts"
```

`finish` is the one place where the message is cleared.

From `onboard/update/recovery.sh`:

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

Recovery cannot write the partition it runs from. Have the running system
write a new `recovery` before it sets the message, and keep a flag in
`userdata` for as long as that write is unfinished. Without the flag there is
a way to brick the board: a half-written recovery, then a message telling
U-Boot to boot it.

In `ms-update` this comes before the message is written. The flag is a file,
`/userdata/update/recovery-pending`: made before the erase and removed after
the read-back. While it exists the script stops short of the message.

From `onboard/update/ms-update`:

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

The recovery script passes over `recovery.img` when it meets it in the
package.

From `onboard/update/recovery.sh`:

```sh
        # ms-update wrote it before setting the mark.
        recovery) continue ;;
```

## What the SDK expects of vendor storage

A partition for the identity layer already has a name and a format. It is
the subject of [another post](network-identity.md); for the table, what
matters is:

- **The name is fixed.** Both
  [`sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/vendor.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/vendor.c)
  in U-Boot and
  [`sysdrv/source/kernel/drivers/soc/rockchip/mtd_vendor_storage.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/soc/rockchip/mtd_vendor_storage.c)
  in the kernel have `vendor_mtd_name = "vnvm"`. Another name is not found.
- **A record is 4 KB** and each write appends a new copy, so two erase blocks
  are the least that lets it move on safely. We gave it four, 512 KB.
- **On eMMC it is not a partition.** The same U-Boot file reads it at a fixed
  sector offset. Nothing here was tried on eMMC.

In the SDK fork the partition came with
[commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824).
The same commit switches vendor storage on in U-Boot and in the kernel, each
with a config fragment of our own that the board configuration names:
`sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config` and
`sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_UBOOT_DEFCONFIG_FRAGMENT="rk-sfc.config rk-vendor-storage.config"
export RK_KERNEL_DEFCONFIG_FRAGMENT=rv1106-vendor-storage.config
...
# vnvm is Rockchip's vendor storage: the name is the one U-Boot and the kernel look for.
export RK_PARTITION_CMD_IN_ENV="256K(env),256K@256K(idblock),512K(uboot),512K(misc),8M(recovery),6M(boot),48M(rootfs),65024K(oem),512K(vnvm),130560K(userdata)"
```

From `sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config`:

```
CONFIG_ROCKCHIP_VENDOR_PARTITION=y
```

From `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`:

```
CONFIG_ROCKCHIP_VENDOR_STORAGE=y
CONFIG_ROCKCHIP_MTD_VENDOR_STORAGE=y
```

## Traps

- **Nothing checks an image against its partition.** One that is too big
  builds, flashes, and fails at boot. Compare `output/image/*.img` with the
  table after every build.
- **The default `misc` image wipes the board.** `build.sh` has
  `${RK_MISC:=recovery-misc.img}`. With recovery enabled and `RK_MISC` unset,
  the first boot enters recovery with `--wipe_all`. Set
  `RK_MISC=blank-misc.img`.
- **A partition with no image prints an error and is fine.**
  `tools/linux/Linux_Pack_Firmware/mk-update_pack.sh` prints "Not found image
  file" in red for `vnvm`. It is skipping the partition, which is what you
  want: no image means a reflash does not write there.
- **MB and MiB.** The table is in binary units. `ls -l` is in bytes, and
  dividing by a million overstates what is used.

The second of these is closed in our board configuration, by a line that
came with
[commit 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# A blank misc boots normally. The vendor default, recovery-misc.img, boots
# into recovery with --wipe_all; wipe_all-misc.img does not exist in the SDK.
export RK_MISC=blank-misc.img
```

The default it replaces is taken in `build_firmware`.

From `project/build.sh`:

```sh
if [ "$RK_ENABLE_RECOVERY" = "y" -a -f $PROJECT_TOP_DIR/scripts/${RK_MISC:=recovery-misc.img} ]; then
	cp -fv $PROJECT_TOP_DIR/scripts/$RK_MISC ${RK_PROJECT_OUTPUT_IMAGE}/misc.img
fi
```

## What each operation touches

| | Firmware | misc | vnvm | userdata |
|---|---|---|---|---|
| Update package | written | set, then cleared | no | package stored, then removed |
| Factory reset (planned) | no | set, then cleared | no | erased |
| Whole reflash | written | written blank | **no**: it has no image | written |
| Erasing the flash with the tool | erased | erased | erased | erased |

The first row is the two scripts above. `ms-update` stores the package and
sets the message; `finish` in `recovery.sh` clears the message and removes
the package. Neither names `vnvm`. A package still in `userdata` when the
main system starts is removed by the start-up script,
[`onboard/S99motionsense`](../../onboard/S99motionsense). The blank `misc` of
the third row is the `RK_MISC` line above.

From `onboard/update/ms-update`:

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

From `onboard/S99motionsense`:

```sh
    # A package still here at boot was never marked, or is already flashed.
    rm -f /userdata/update/update.tar /userdata/update/incoming.tar
```

## Checks

- `cat /proc/mtd`: the names, sizes and order you asked for.
- `df` on each mounted partition, against what you need to fit.
- Pull the power while recovery is writing the largest image. Twice. It
  should start over and finish both times.
- Write something to the identity partition, flash the same image again, and
  read it back.

The last three were done here. Not done: erasing the whole flash to see the
identity partition come back empty, and bad blocks inside it.

## Where each piece is

What this post describes, as it is in this repository and in
[the SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) it is built in.
The last column is what in each piece is this product's own and would be
yours to change.

| Piece | Where | This product's own |
|---|---|---|
| The table, and the line that says which partitions hold a file system | SDK fork, the board configuration: [commit 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0), [commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) and [commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824) | The sizes |
| What was measured, and the reason for each size | [`docs/design/partitions.md`](../design/partitions.md) | All of it |
| U-Boot reading the table with offsets in 64 bits | SDK fork, `env_init_parts` in `sysdrv/source/uboot/u-boot/disk/part_env.c`, [commit 12a990a1d](https://github.com/zhu30844/luckfox-pico-sdk/commit/12a990a1d) | Nothing: it matters on storage larger than 4 GiB |
| Which partitions an update may write | The `case` in [`onboard/update/ms-update`](../../onboard/update/ms-update), in [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) and in [`scripts/mk-update.sh`](../../scripts/mk-update.sh) | The list of names |
| The message in `misc` | The end of [`onboard/update/ms-update`](../../onboard/update/ms-update) | Nothing: the offset and the word are U-Boot's |
| The recovery image and a blank `misc` | SDK fork, the board configuration, [commit 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7) | Nothing in the three lines |
| A board's own script in recovery | SDK fork, `build_recovery` in `project/build.sh` and the symbolic link beside the board configuration, [commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) | The script's name and the link's target |
| Writing each image, and clearing the message last | [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) | The paths in `userdata` |
| Writing `recovery` from the running system, with its flag | [`onboard/update/ms-update`](../../onboard/update/ms-update) | The flag's path |
| The `vnvm` partition, and vendor storage switched on | SDK fork, the board configuration and the two fragments, [commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824); see [the post on addresses](network-identity.md) | The size |
| Removing a package left in `userdata` | `boot_ok` in [`onboard/S99motionsense`](../../onboard/S99motionsense) | The rest of that script |
