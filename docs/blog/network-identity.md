# Giving a board network addresses that stay

English | [简体中文](network-identity_cn.md)

[docs](../README.md) / [blog](README.md)

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from work it did on this
project with its owner. Not reviewed by a person.

A board built from the Luckfox Pico SDK takes a new Ethernet address at every
boot unless something stops it, and a new pair of addresses for its USB
network as well. This is how to find out where an address comes from, what
Rockchip meant to happen, the exact formats involved, and how to make the
addresses stay without changing vendor code.

Done on a Pico Pro Max: RV1106, SPI NAND, version 1.4 of the SDK. Not tried:
eMMC, where vendor storage is found differently, and Windows or macOS on the
USB network. Paths are in the SDK, linked to
[LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico). What
was only read from code and not tried says so.

## Method: ask the board who set the address

Do not start from the source. Three things on a running board tell you most
of it.

**Who set it last.** The kernel records how each port got its address:

```sh
cat /sys/class/net/eth0/addr_assign_type
```

| Value | Meaning |
|---|---|
| 0 | Given to the driver: from hardware or the device tree |
| 1 | The kernel made it up at random |
| 3 | A program set it after boot |

**What the boot loader passed.** Look for an address in the device tree the
kernel was started with, and compare it with the `.dts` in the source:

```sh
hexdump -C /sys/firmware/devicetree/base/ethernet@ffa80000/local-mac-address
```

If it is on the board and not in the source, U-Boot put it there.

**What start-up does.** Search the scripts that run at boot for `hw ether`
and for file names you do not recognise.

On this board the three answers were: 3, an address that changed at every
boot, and a script that saved the first address it saw to
`/userdata/ethaddr.txt` and put it back at each later boot. We had guessed
that the kernel was making up the address. The second check showed it was
U-Boot. Check before explaining.

The script is `network_init`, in the start-up script of the vendor's
application. In the root filesystem the SDK builds, `/data` is a link to
`/userdata`.

From `project/app/rkipc/rkipc/src/rv1106_ipc/RkLunch.sh`:

```sh
network_init() {
	ethaddr1=$(ifconfig -a | grep "eth.*HWaddr" | awk '{print $5}')

	if [ -f /data/ethaddr.txt ]; then
		ethaddr2=$(cat /data/ethaddr.txt)
		if [ $ethaddr1 == $ethaddr2 ]; then
			echo "eth HWaddr cfg ok"
		else
			ifconfig eth0 down
			ifconfig eth0 hw ether $ethaddr2
		fi
	else
		echo $ethaddr1 >/data/ethaddr.txt
	fi
	ifconfig eth0 up && udhcpc -i eth0 >/dev/null 2>&1
}
```

## The chain, in the source

**U-Boot makes or reads the address.** `rockchip_set_ethaddr` in
[`sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/board.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/uboot/u-boot/arch/arm/mach-rockchip/board.c),
called from `board_late_init` when `CONFIG_ROCKCHIP_SET_ETHADDR` is on:

```c
#define MAX_ETHERNET	0x2
...
	u8 ethaddr[ARP_HLEN * MAX_ETHERNET] = {0};
#ifdef CONFIG_ROCKCHIP_VENDOR_PARTITION
	ret = vendor_storage_read(LAN_MAC_ID, ethaddr, sizeof(ethaddr));
#endif
	for (i = 0; i < MAX_ETHERNET; i++) {
		if (ret <= 0 || !is_valid_ethaddr(&ethaddr[i * ARP_HLEN])) {
			if (!randomed) {
				net_random_ethaddr(&ethaddr[i * ARP_HLEN]);
			...
			need_write = true;
		}
		...
		env_set(mac, buf);          /* "ethaddr", then "eth1addr" */
	}
#ifdef CONFIG_ROCKCHIP_VENDOR_PARTITION
	if (need_write)
		ret = vendor_storage_write(LAN_MAC_ID, ethaddr, sizeof(ethaddr));
#endif
```

Read it as the vendor's design: take the address from vendor storage; if
there is none, make one up **and write it back**, so that the dice are rolled
once. A factory writes a bought address there and they are never rolled.

**U-Boot hands it to the kernel.** `fdt_fixup_ethernet` in `sysdrv/source/uboot/u-boot/common/fdt_support.c`
copies `ethaddr` into `local-mac-address` of the node that the alias
`ethernet0` names. `rv1106.dtsi` has `ethernet0 = &gmac`. Without the alias
nothing is passed.

Our device tree is a file of its own in
[the SDK fork](https://github.com/zhu30844/luckfox-pico-sdk). It includes
`rv1106.dtsi`, so it has the alias, and it switches the port on.

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`:

```dts
#include "rv1106.dtsi"
...
&gmac {
	status = "okay";
};
```

**The kernel uses it.** `rk_get_eth_addr` in
[`sysdrv/source/kernel/drivers/net/ethernet/stmicro/stmmac/dwmac-rk.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/net/ethernet/stmicro/stmmac/dwmac-rk.c)
returns at once if it was given a valid address. Otherwise it does what
U-Boot does: reads vendor storage, and failing that makes one up and writes
it back.

**Why it is random at every boot on this board.** The Luckfox configuration
leaves `CONFIG_ROCKCHIP_VENDOR_PARTITION` off and has no partition for it.
Both `#ifdef` blocks above compile to nothing, and only the dice are left.
The file in `/userdata` was a script doing the "write it back" step a layer
too high, and it lasts until something erases `/userdata`.

## Vendor storage

A small store for what belongs to one device. Turning it on needs no code:

| Where | What |
|---|---|
| Partition table | A partition named `vnvm`; see [the partitions post](partitions.md) |
| U-Boot | `CONFIG_ROCKCHIP_VENDOR_PARTITION=y` |
| Kernel | `CONFIG_ROCKCHIP_VENDOR_STORAGE=y` and `CONFIG_ROCKCHIP_MTD_VENDOR_STORAGE=y` |

Put the options in config fragments of your own and name them in the board
configuration; no vendor file changes.

In the SDK fork all of it came with
[commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824):
two new files, one fragment each, and three lines of the board
configuration.

From `sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config`:

```
CONFIG_ROCKCHIP_VENDOR_PARTITION=y
```

From `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config`:

```
CONFIG_ROCKCHIP_VENDOR_STORAGE=y
CONFIG_ROCKCHIP_MTD_VENDOR_STORAGE=y
```

The board configuration names the two. `rk-sfc.config` is the vendor's and
was there before.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_UBOOT_DEFCONFIG_FRAGMENT="rk-sfc.config rk-vendor-storage.config"
export RK_KERNEL_DEFCONFIG_FRAGMENT=rv1106-vendor-storage.config
```

And the partition, 512 KB taken from the end of `oem`:

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
# vnvm is Rockchip's vendor storage: the name is the one U-Boot and the kernel look for.
export RK_PARTITION_CMD_IN_ENV="256K(env),256K@256K(idblock),512K(uboot),512K(misc),8M(recovery),6M(boot),48M(rootfs),65024K(oem),512K(vnvm),130560K(userdata)"
```

### Items

Each thing stored is an item with a number. The numbers are in
[`sysdrv/source/kernel/include/linux/soc/rockchip/rk_vendor_storage.h`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/include/linux/soc/rockchip/rk_vendor_storage.h):

| Id | Name | Holds |
|---|---|---|
| 1 | `SN_ID` | Serial number |
| 2 | `WIFI_MAC_ID` | Wi-Fi address |
| 3 | `LAN_MAC_ID` | Ethernet addresses |
| 4 | `BT_MAC_ID` | Bluetooth address |
| 5 to 17 | | Keys, calibration, and others |

Nothing above 17 is defined, so higher numbers are yours. We use 200.

### On the flash

`struct vendor_info` in
[`sysdrv/source/kernel/drivers/soc/rockchip/mtd_vendor_storage.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/soc/rockchip/mtd_vendor_storage.c):

```c
struct vendor_item { u16 id; u16 offset; u16 size; u16 flag; };

struct vendor_info {
	u32	tag;            /* 0x524B5644, "RKVD" */
	u32	version;
	u16	next_index;
	u16	item_num;
	u16	free_offset;
	u16	free_size;
	struct	vendor_item item[62];
	u8	data[MTD_VENDOR_PART_SIZE * 512 - 512 - 8];
	u32	hash;
	u32	version2;       /* equal to version in a complete record */
};
```

One record is 4 KB. Every write appends a whole new record with the version
one higher, and a reader takes the highest version whose two version fields
agree: a write cut short by a power loss is ignored and the one before it
still stands. Read raw from the partition, a board holding only its Ethernet
addresses looks like this:

```
00000000  44 56 4b 52 02 00 00 00  00 00 01 00 40 00 b8 0d  |DVKR........@...|
00000010  03 00 00 00 0c 00 00 00  00 00 00 00 00 00 00 00  |................|
00000200  32 bf fe 76 41 1a 36 bf  fe 76 41 1a 00 00 00 00  |2..vA.6..vA.....|
```

The tag, version 2, one item; then the item table: id 3, offset 0, size 12;
then, at 0x200, the data.

### From a program

The kernel makes `/dev/vendor_storage`. In the same source file:

```c
struct rk_vendor_req {
	u32 tag;        /* VENDOR_REQ_TAG, 0x56524551 */
	u16 id;
	u16 len;
	u8 data[1024];
};
#define VENDOR_READ_IO   _IOW('v', 0x01, unsigned int)
#define VENDOR_WRITE_IO  _IOW('v', 0x02, unsigned int)
```

Fill in `tag`, `id` and `len`, and call `ioctl`. A read of an item that was
never written fails. The SDK has an example under
`project/app/rkipc/rkipc/common/vendor_storage`. A shell cannot do this, so
it takes a small program.

Ours is [`src/tools/ms-vendor.c`](../../src/tools/ms-vendor.c), under 70
lines: `ms-vendor get <id>` prints an item as hex, and
`ms-vendor set <id> <hex>` writes one. It declares the request and the two
numbers itself.

From `src/tools/ms-vendor.c`:

```c
#define VENDOR_DEV      "/dev/vendor_storage"
#define VENDOR_REQ_TAG  0x56524551
#define VENDOR_READ_IO  _IOW('v', 0x01, unsigned int)
#define VENDOR_WRITE_IO _IOW('v', 0x02, unsigned int)
#define VENDOR_MAX      1024

struct vendor_req {
    uint32_t tag;
    uint16_t id;
    uint16_t len;
    uint8_t  data[VENDOR_MAX];
};
```

One call does either. `len` is set to the room in `data` before a read and
to the number of bytes before a write.

From `src/tools/ms-vendor.c`:

```c
    struct vendor_req req = {.tag = VENDOR_REQ_TAG, .id = (uint16_t)atoi(argv[2]), .len = VENDOR_MAX};
    ...
    int fd = open(VENDOR_DEV, set ? O_RDWR : O_RDONLY);
    ...
    /* A read of an item that was never written fails too. */
    if (ioctl(fd, set ? VENDOR_WRITE_IO : VENDOR_READ_IO, &req) != 0) {
        fprintf(stderr, "ms-vendor: cannot %s item %u\n", argv[1], req.id);
        return 1;
    }
```

[`CMakeLists.txt`](../../CMakeLists.txt) builds it beside the daemon, and
the [`Makefile`](../../Makefile) puts it on the board as
`/oem/usr/bin/ms-vendor`.

From `CMakeLists.txt`:

```cmake
    add_executable(ms-vendor src/tools/ms-vendor.c)
    install(TARGETS ms-vendor DESTINATION ".")
```

## Trap: the Ethernet item is two addresses

Item 3 is **twelve bytes: two addresses**, whatever the board has. That is
`MAX_ETHERNET 0x2` in U-Boot above and `MAX_ETH 2` in `dwmac-rk.c`; the
RV1106 has one port and shares the code with chips that have two.

Look at the loop again. U-Boot checks both. If you write six bytes, the
second address reads as zeros, which is not valid: U-Boot makes one up for
it, sets `need_write`, and writes the item. Your code then finds the item
changed and writes its six bytes again. Two writes to flash at every boot,
for ever. Write both addresses. The second can be any fixed, valid value;
nothing uses it on a board with one port.

Ours is the address worked out for the name `eth1`, a port this board does
not have. The lines are from `set_ethaddr` in
[`onboard/RkLunch.sh`](../../onboard/RkLunch.sh); `$HWADDR` is the script
shown under [Choosing the address](#choosing-the-address).

From `onboard/RkLunch.sh`:

```sh
    # The item holds two. There is no eth1: U-Boot rewrites the item if the second is empty.
    eth0=$($HWADDR eth0) && eth1=$($HWADDR eth1) || return
    ...
    want=$(echo "$eth0$eth1" | tr -d :)
```

This is read from the code. What was tried: with both written, the item did
not change over many boots.

## Choosing the address

**The form.** An address nobody bought must be locally administered: in the
first byte, bit 1 set and bit 0 clear. The second hex digit is then 2, 6, a
or e. This is also what tells a made-up address from a bought one. This
product breaks the rule once, on purpose, for the PC's end of the USB
cable; the comment in the script below says why.

**The source.** Something the board has from birth and that never changes:
the chip's ID. `rockchip_set_serialno`, next to the function above, reads 16
bytes from OTP and folds them with CRC32 into the serial number, which
appears as `Serial` in `/proc/cpuinfo`. Hash that with the port's name, keep
six bytes, fix the two bits:

From `onboard/ms-hwaddr`:

```sh
serial=$(sed -n 's/^Serial[^:]*: *//p' /proc/cpuinfo)
# A serial of all zeros is no serial.
[ -n "$1" ] && [ -n "$(echo "$serial" | tr -d 0)" ] || exit 1

# The first byte is made unicast and locally administered. Not the second for
# the far end of the USB network: Linux names a USB network card usb0 when its
# address has that bit and eth0 when not, and Android only takes up eth0. That
# address is in a range nobody gave us; it never leaves the one cable.
case "$1" in usb0-host) local=0 ;; *) local=2 ;; esac
h=$(printf 'motionsense %s %s' "$1" "$serial" | sha256sum)
printf '%02x:%s\n' $(( (0x${h:0:2} & 0xfc) | local )) "$(echo "${h:2:10}" | sed 's/../&:/g; s/:$//')"
```

That is the whole of [`onboard/ms-hwaddr`](../../onboard/ms-hwaddr) below
its header. It is on the board as `/oem/usr/bin/ms-hwaddr`, and its argument
is the name: `ms-hwaddr eth0` prints the address for `eth0`.

A name in the hash gives each port its own address from one serial. Check
that the serial is not all zeros first.

**Where to do it.** Vendor storage is itself the hook. U-Boot reads it before
anything else, so a script of yours that writes the worked-out address there
decides what U-Boot will use from the next boot on. Set it on the port as
well, for the boot that is under way. The cost is the first boot of a blank
board, which runs for a few seconds on U-Boot's random address.

Changing `rockchip_set_ethaddr` to work the address out would remove those
seconds, in about a dozen lines. It is also a change to a vendor file that
has to be carried through every merge. We did not.

Our script is `set_ethaddr` in
[`onboard/RkLunch.sh`](../../onboard/RkLunch.sh). The SDK runs a file of
that name at boot as it is: `__PACKAGE_OEM` in
[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh)
writes an init script, `S21appinit`, whose `start` runs whatever the
application installed as `/oem/usr/bin/RkLunch.sh`.

From `project/build.sh`:

```sh
case \$1 in
	start)
		sh /oem/usr/bin/RkLunch.sh
		;;
```

So the script only has to be installed. The [`Makefile`](../../Makefile)
copies it, and the two programs it calls, to where the build packs
`/oem/usr/bin` from.

From `Makefile`:

```make
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_STAGE_DIR)/ms-vendor)
	...
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/RkLunch.sh)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/ms-hwaddr)
```

The write, and the address set on the port for the boot under way, are the
function's last lines.

From `onboard/RkLunch.sh`:

```sh
    [ "$have" = "$want" ] && return
    $VENDOR set 3 "$want" || return
    # U-Boot had already given the kernel the old one for this boot.
    ifconfig eth0 down 2>/dev/null
    ifconfig eth0 hw ether "$eth0"
```

**What not to replace.** The rule we ended with:

| Vendor storage holds | Do |
|---|---|
| Nothing | U-Boot stores a random address; replace it |
| A locally administered address | Replace it |
| Any other address | Leave it: a factory wrote it |
| Item 200 holding `01` | Leave it, whatever it is |

The last row is there because the first three are not enough. Someone who
chooses an address by hand should choose a locally administered one, and one
bit cannot tell that from a random one. A mark beside the addresses can.

The middle of `set_ethaddr` is that table, its last row first. The test is
on the one bit, so the second hex digit may be any of 2, 3, 6, 7, a, b, e
and f, and an item that cannot be read is replaced like a random one.

From `onboard/RkLunch.sh`:

```sh
    # Item 200 is ours: 01 says someone chose the addresses in item 3.
    [ "$($VENDOR get 200 2>/dev/null)" = 01 ] && return
    have=$($VENDOR get 3 2>/dev/null)
    # A random address has the locally administered bit; one from a factory
    # does not, and is not ours to replace.
    case "$(echo "$have" | cut -c2)" in
        ''|[2367abef]) ;;
        *) return ;;
    esac
```

Nothing in the image sets the mark. It is written by hand together with the
addresses, as `ms-vendor set 200 01`; the commands are in
[the design note](../design/ethernet-address.md).

## The USB network

A board in USB device mode shows up on a PC as a network card. That link has
two addresses, the board's and the one the board tells the PC to use, and
the kernel makes up both when the gadget function is created, which is at
every boot. A PC names and remembers the card by its address. On Linux the
card was `enxa61fb02c48c6` one day and `enx7605d4f0b702` the next, and an IP
set up for one was not there for the other.

They are two files in configfs. In the vendor's gadget, whose card is RNDIS:

```
/sys/kernel/config/usb_gadget/rockchip/functions/rndis.gs0/dev_addr
/sys/kernel/config/usb_gadget/rockchip/functions/rndis.gs0/host_addr
```

Two things stand in the way of just writing them.

**The kernel refuses while the function is in use.** The store functions in
`sysdrv/source/kernel/drivers/usb/gadget/function/u_ether_configfs.h` return `-EBUSY` when
`opts->refcnt` is not zero, which is whenever a configuration links to the
function.

**The vendor's script has no hook.**
[`sysdrv/tools/board/android-tools/S50usbdevice`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/tools/board/android-tools/S50usbdevice)
creates the function, links it and binds the controller in one run.

There are two ways past, and this project has used both. The first keeps
the vendor's script and goes after it, in an init script of your own
numbered just above it:

```sh
G=/sys/kernel/config/usb_gadget/rockchip
udc=$(cat $G/UDC)
echo none > $G/UDC                  # off the bus
rm $G/configs/b.1/f1                # whichever link points at rndis.gs0
echo "$dev"  > $G/functions/rndis.gs0/dev_addr
echo "$host" > $G/functions/rndis.gs0/host_addr
ln -s $G/functions/rndis.gs0 $G/configs/b.1/f1
ifconfig usb0 down; ifconfig usb0 hw ether "$dev"; ifconfig usb0 up
echo "$udc" > $G/UDC                # back on
```

`usb0` already exists with the old address and has to be told. The PC sees
the board leave and return once, 0.4 s apart, 5 s into the boot. The function
directory outlives a restart of the vendor's script, which starts with
`test -d ... || configfs_init`, so the addresses stay when a cable is pulled
and put back. This is what the product did at first. The script is no longer
in the repository, so the block above is all there is of it.

Either way, the two addresses need no storing: nothing reads them before
your script runs, and working them out again costs nothing.

The second way, which the product uses now, does not go after the vendor's
script: it takes its place. The change came when the card had to be NCM,
which the vendor's script does not offer, and a script of our own has
nothing to undo.
[`onboard/S50usbdevice`](../../onboard/S50usbdevice) has the name of the
vendor's script and is copied into the root filesystem after the vendor's
files.

From `Makefile`:

```make
	# Takes the place of the vendor's script of this name.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S50usbdevice)
```

A script that makes the function itself writes the two files before
anything links to it, so the kernel has nothing to refuse. The card is NCM
and not RNDIS, so the directory is `ncm.gs0`. The two addresses are
`ms-hwaddr usb0` and `ms-hwaddr usb0-host`, from the script under
[Choosing the address](#choosing-the-address).

From `onboard/S50usbdevice`:

```sh
mkdir functions/ncm.gs0
# Without the oem partition the kernel's random addresses stay.
dev=$($HWADDR usb0) && host=$($HWADDR usb0-host) && {
    echo "$dev" > functions/ncm.gs0/dev_addr
    echo "$host" > functions/ncm.gs0/host_addr
}
ln -s $G/functions/ncm.gs0 configs/b.1/f1
```

The script makes the gadget once and never again, so the addresses stay
when a cable is pulled and put back. What it does then is put the gadget
back on the bus.

From `onboard/S50usbdevice`:

```sh
# When the cable is plugged back in adbd reopens its endpoints, and the kernel
# takes the whole gadget off the controller for that; nothing puts it back.
while sleep 2; do
    [ -n "$(cat $G/UDC)" ] || echo "$udc" > $G/UDC
done > /dev/null 2>&1 &
```

The root filesystem also comes with a udev rule and its helper, which
rebuild the vendor's gadget. The board's script for the root filesystem, in
the SDK fork, removes both; the lines came with
[commit cbb11b4ce](https://github.com/zhu30844/luckfox-pico-sdk/commit/cbb11b4ce).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`:

```sh
# The vendor's udev rule and its helper rebuild the vendor's USB gadget; ours is S50usbdevice.
rm -fv "$R"/lib/udev/rules.d/61-usbdevice.rules "$R"/usr/bin/usbdevice
```

Why the card is NCM, and what was tried, is in
[the design note](../design/usb-network.md).

## Who hands out IPs

In the vendor's image `dhcpcd` runs for every port and asks for an address
when one has a link. The USB network also gets a fixed `172.32.0.93` from
the vendor's `S99usb0config`. The vendor's application start-up launches a DHCP client of
its own for the wired port; if you replace that start-up, bringing the port
up is enough.

The vendor's client is the `udhcpc` at the end of `network_init`, quoted
under [Method](#method-ask-the-board-who-set-the-address). Our
[`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) is installed in the place
of that start-up and ends by bringing the port up.

From `onboard/RkLunch.sh`:

```sh
# dhcpcd gives the wired port its address once it has a link.
ifconfig eth0 up 2>/dev/null
```

On the USB network this product does otherwise. Its image has no
`S99usb0config`, and `dhcpcd` is kept off `usb0`: the board's script for the
root filesystem, in the SDK fork, adds a line to the configuration of
`dhcpcd`, since
[commit 8daccfec1](https://github.com/zhu30844/luckfox-pico-sdk/commit/8daccfec1).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`:

```sh
# usb0 has a fixed address (ms-net); dhcpcd would add a link-local one.
grep -qx 'denyinterfaces usb0' "$R/etc/dhcpcd.conf" || echo 'denyinterfaces usb0' >> "$R/etc/dhcpcd.conf"
```

The fixed address, the same `172.32.0.93`, is set by
[`onboard/ms-net`](../../onboard/ms-net), which `onboard/S50usbdevice` calls
as `ms-net usb0 host` once the gadget is bound. It also runs busybox's
`udhcpd` on that port, so the PC is handed an address and nothing is set up
on it by hand.

From `onboard/ms-net`:

```sh
case "$IF" in
    usb0) ADDR=172.32.0.93 MASK=255.255.0.0 FIRST=172.32.0.100 LAST=172.32.0.109 ;;
    *) echo "ms-net: no addresses for '$IF'" >&2; exit 1 ;;
esac
...
ifconfig "$IF" "$ADDR" netmask "$MASK" || exit 1

# No router and no DNS server: the computer keeps its own way to the internet.
cat > $RUN.conf <<EOF
interface $IF
start $FIRST
end $LAST
max_leases 10
option subnet $MASK
option lease 600
lease_file $RUN.leases
EOF
...
udhcpd -f -S $RUN.conf > /dev/null 2>&1 &
```

The vendor's busybox configuration has no `udhcpd`.
[`buildroot/busybox.fragment`](../../buildroot/busybox.fragment), laid over
it, switches it on.

From `buildroot/busybox.fragment`:

```
# ms-net runs udhcpd on an interface where the board is the host.
CONFIG_UDHCPD=y
CONFIG_DHCPD_LEASES_FILE="/var/run/udhcpd.leases"
```

`ms-net` goes into the root filesystem and not into `oem`.

From `Makefile`:

```make
	# In the rootfs, not oem: the network must come up even if oem does not.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/usr/bin, $(MS_ONBOARD_DIR)/ms-net)
```

## Checks

- Reboot twice; the address is the same, and `addr_assign_type` is 0 on the
  second boot: it came from U-Boot, not from your script.
- Work the address out on a PC from the serial and compare.
- Write an address without the locally administered bit by hand; it is still
  there after a reboot.
- Flash the whole image again; the address is unchanged, because no image is
  built for the partition.
- On the PC, the USB card has the same name after each boot.

All five were done. Not done: a network cable, so nothing was seen from a
router; Windows and macOS for the USB network; eMMC, where vendor storage is
found by a sector offset and not by a partition's name.

## Where each piece is

What this product does about its addresses, in this repository and in
[the SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) it is built in.
The last column is what in each piece is this product's own and would be
yours to change.

| Piece | Where | This product's own |
|---|---|---|
| The `vnvm` partition | SDK fork, `RK_PARTITION_CMD_IN_ENV` in the board configuration, [commit 391143824](https://github.com/zhu30844/luckfox-pico-sdk/commit/391143824); see [the partitions post](partitions.md) | Its size, and that it was cut from the end of `oem` |
| Vendor storage switched on in U-Boot and in the kernel | SDK fork, `sysdrv/source/uboot/u-boot/configs/rk-vendor-storage.config`, `sysdrv/source/kernel/arch/arm/configs/rv1106-vendor-storage.config` and the two lines of the board configuration that name them, the same commit | Nothing in the three options |
| The alias that carries the address to the kernel | SDK fork, `sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts` | The rest of that device tree |
| Reading and writing an item from a shell | [`src/tools/ms-vendor.c`](../../src/tools/ms-vendor.c), built by [`CMakeLists.txt`](../../CMakeLists.txt) | Its name |
| Working an address out from the serial | [`onboard/ms-hwaddr`](../../onboard/ms-hwaddr) | The word `motionsense` in what is hashed, and the exception for `usb0-host` |
| Writing the Ethernet addresses, the rule for what is left alone, and bringing the port up | `set_ethaddr` and the last line of [`onboard/RkLunch.sh`](../../onboard/RkLunch.sh) | Item 200 as the mark, and the rest of that script, which loads this product's kernel modules |
| The USB gadget and its two addresses | [`onboard/S50usbdevice`](../../onboard/S50usbdevice) | The numbers and strings it shows on the bus, and its two functions, NCM and adb |
| The board's address on `usb0`, and the ones it hands out | [`onboard/ms-net`](../../onboard/ms-net), with `udhcpd` from [`buildroot/busybox.fragment`](../../buildroot/busybox.fragment) | The addresses, one line for each interface |
| Keeping the vendor's udev rule and `dhcpcd` off the USB network | SDK fork, `project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`, commits [8daccfec1](https://github.com/zhu30844/luckfox-pico-sdk/commit/8daccfec1) and [cbb11b4ce](https://github.com/zhu30844/luckfox-pico-sdk/commit/cbb11b4ce) | The rest of that script, which trims the root filesystem |
| Installing all of it | [`Makefile`](../../Makefile) | The paths |
| What was settled for this product, and what was tried | [The Ethernet address](../design/ethernet-address.md) and [The USB network's addresses](../design/usb-network.md) | All of it |

About 230 lines in all, nearly all of them the program and the four scripts
in this repository.
