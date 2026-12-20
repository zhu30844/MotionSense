# Network

English | [简体中文](network_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `NET`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## NET-1: An address by DHCP on Ethernet

**Definition.** On Ethernet the board takes its address from the network's
DHCP server.

**Description.** None yet.

**Notes.** Written in [README](../../README.md#usage),
[modules.md](../design/modules.md#the-fallback-address-on-ethernet). The
board hands out no addresses on Ethernet.

## NET-2: A network card on a USB cable

**Definition.** On a USB cable to a computer or a phone the board is a
network card with a fixed address, and hands the other end its address.

**Description.** The board is at `172.32.0.93`. The other end gets one of
ten addresses, with no router and no DNS server in the lease, so its own way
to the internet is left alone. The card is NCM, which Linux, macOS, Windows
11 and Android take up. After the cable is pulled and put back, the board is
on the bus again in about two seconds.

**Notes.** Written in [usb-network.md](../design/usb-network.md),
[decisions.md](../roadmap/decisions.md#decided). Tried with Linux, and with
Android by hand. Not tried with macOS and Windows.

## NET-3: Hardware addresses that stay

**Definition.** The board's hardware addresses, on Ethernet and on USB, are
the same at every boot and after the image is flashed again.

**Description.** Each is worked out from the chip's serial. The Ethernet
address is kept in vendor storage, which neither an update nor a reflash
writes. An address a factory wrote there, and one marked as chosen by hand,
are left alone.

**Notes.** Written in [ethernet-address.md](../design/ethernet-address.md),
[usb-network.md](../design/usb-network.md). Taking the address from the chip
on the baseboard is part of PLAT-4.

## NET-4: A fixed address when nobody answers

**Definition.** When no DHCP server answers on Ethernet the board takes a
fixed address, so a computer wired straight to it and set by hand reaches
it.

**Description.** The address is `10.93.0.1`, with netmask `255.255.255.0`.
The board still hands out no addresses on Ethernet. Every board has the same
address, so two of them on one switch with no DHCP server collide; the
address is to be in the manual and on the label.

**Notes.** Written in
[modules.md](../design/modules.md#the-fallback-address-on-ethernet),
[decisions.md](../roadmap/decisions.md#decided). Not built and not tried.

## NET-5: Wi-Fi

**Definition.** The board is reached over Wi-Fi, as a client or as an access
point.

**Description.** The provisional plan: pressing the network button opens an
access point for ten minutes, through which only the camera can be reached.
Its password is a default for each device, printed on the label, and the
OLED shows a QR code that joins it.

**Notes.** Written in
[milestones.md](../roadmap/milestones.md#the-network-button-a-provisional-plan),
[decisions.md](../roadmap/decisions.md#decided). None of it is built and it
may change. It waits for the Wi-Fi card. The network button stays after 2.0
for now.

## NET-6: A host name with the serial

**Definition.** The board's host name ends in four characters of the chip's
serial, so that the label on the case can match it.

**Description.** None yet.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#open). Not
built.
