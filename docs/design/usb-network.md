# The USB network's addresses

English | [简体中文](usb-network_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-05

The USB network has two: the board's end, `usb0`, and the one the board tells
the PC to use for its end. The kernel makes up both at random each time the
gadget is created, which is at every boot. A PC names and remembers a network
card by its address, so to it the board was a new card at every boot, and
whatever had been set up for the last one, a fixed IP for instance, was gone.

`ms-hwaddr <name>` prints the address worked out for a name, in the same way
as the Ethernet one: `ms-hwaddr usb0` and `ms-hwaddr usb0-host` are these two,
and `ms-hwaddr eth0` is what `RkLunch.sh` uses.

The second is the one exception to the form: it does not have the locally
administered bit. Linux names a USB network card `usb0` when its address has
that bit and `eth0` when it does not, and Android's Ethernet service only
takes up `eth0`; with the bit, an Android phone enumerated the board and
then made no use of it. An address without the bit lies in a range that was never
given to this project. It is used on the one cable between the board and the
computer or phone and nowhere else.

MotionSense builds the USB gadget itself, in its own `S50usbdevice`. The file
has the name of the vendor's script and takes its place in the image, since
what the app installs under `root/` is copied over the rootfs after the
vendor's files. The vendor's script has the kind of network card fixed as
RNDIS, which macOS does not take up, offers no NCM, and leaves the addresses
random. Ours makes two functions and nothing else: an NCM network card, which
Linux, macOS, Windows 11 and Android take up, with the two worked-out
addresses, and adb. Older Windows is not catered for. The addresses are not
kept in vendor storage: nothing reads them before this script does, and
working them out again costs nothing.

On the bus the board is `1d6b:0104`, the Linux Foundation's numbers for a
composite gadget made with Linux, with the strings `rockchip` and `rv1106g`.
Rockchip's own vendor number, which the vendor's script uses, is not ours to
give a new product number under. In Maskrom mode the board is still
`2207:110c`: that comes from the chip's ROM.

The vendor's udev rule `61-usbdevice.rules` runs `usbdevice` at every change
of USB state. That helper looks for `adb` in the configuration's name and,
finding it, would rebuild the gadget through `S50usbdevice restart`. The
Pro Max image no longer has the rule or the helper: `motionsense-rootfs-post.sh`
removes them. Our script also leaves the configuration without a name, so on
an image that still has them they do nothing.

Tried on a Pro Max: a Linux PC sees the board once at boot, some 4 s in,
takes it up with `cdc_ncm` and gets its address from it, and adb works; an
Android phone showed an Ethernet connection and got its address from the
board when the same NCM card and addresses were set up by hand. Not tried: macOS and
Windows.

The same script then calls `ms-net usb0 host`. `ms-net` puts an interface in a
role, and `host` is the only one so far: the board takes a fixed address,
`172.32.0.93` with netmask `255.255.0.0` on `usb0`, and busybox's `udhcpd`
hands the computer on the other end one of `172.32.0.100` to `.109`. The
addresses are a table in `ms-net`, one line for each interface, so the board's
address and the range given out cannot drift apart. The lease carries no
router and no DNS server, so the computer's own way to the internet is left
alone, and `udhcpd` binds to the one interface it is started for. `ms-net` is
in the rootfs, not in oem, so the USB network comes up without the oem
partition. Tried on a Pro Max with a Linux PC set to obtain its address
automatically: it got `172.32.0.100` and kept its default route.

It then stays in the background. When the cable is unplugged and plugged back
in, adbd reopens its endpoints, and the kernel answers that by taking the
whole gadget off the controller: `UDC` in the gadget's configfs directory goes
empty and the board is gone from the bus, though it is running and `usb0`
still has its address. Every two seconds the script looks at `UDC` and writes
the controller's name back if it is empty. The vendor's `S99usb0config`
restarted the vendor's script instead, which takes every function out of the
configuration and links it again. Tried on a Pro Max: the PC has the board
back about two seconds after the plug goes in, with the same addresses.

Tried on a Pro Max: `usb0` has the same address, and the PC's card the same
address and so the same name, after every boot and after the cable is pulled
and put back. With the vendor's script the PC's card had a new name at every
boot.

This is what was built here. The same subject on any board with this SDK is
in [the post on network addresses](../blog/network-identity.md#the-usb-network).
