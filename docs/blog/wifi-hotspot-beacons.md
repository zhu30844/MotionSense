# A wifi hotspot that sends no beacons

English | [简体中文](wifi-hotspot-beacons_cn.md)

[docs](../README.md) / [blog](README.md)

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from work it did on this
project with its owner. Not reviewed by a person.

You have the Luckfox Pico SDK, a board, and an SDIO wifi card with an
RTL8723BS on it, and you want the board to be a hotspot. It comes up, a phone
joins, pages load. Then under load the phone stalls for seconds and drops,
and a laptop cannot stay joined at all. This is how to bring the card up, how
to tell that the hotspot is sending no beacons, why this driver does that,
the one line of configuration that fixes it, and what the card does once
fixed.

Done on a Pico Pro Max, RV1106, kernel 5.10.160, version 1.4 of the SDK, with
the card in the board's own card slot. One card and one board were tried. The
clients were a rooted Android phone and a Linux
workstation with an Intel card, both 1 to 3 m away. Paths are in the SDK,
linked to
[LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico). What
was only read from code and not seen on the board says so.

## Bringing the card up

The kernel side is already built. The SDK's kernel has `CONFIG_RTL8723BS=m`,
the driver from the kernel's staging tree, and its modules are in the image.
The card answers on the SDIO bus without any of them:

```sh
grep SDIO_ID /sys/bus/sdio/devices/*/uevent     # SDIO_ID=024C:B723
```

Three things have to be added to the image, all in the buildroot
configuration:

- **Firmware.** The driver asks for `rtlwifi/rtl8723bs_nic.bin`. In the
  firmware collection that name is a link to `rtl8723bu_nic.bin`, the same
  chip on USB. `BR2_PACKAGE_LINUX_FIRMWARE_RTL_87XX` installs the file; the
  link is yours to add.
- **wpa_supplicant with AP mode:** `BR2_PACKAGE_WPA_SUPPLICANT`,
  `BR2_PACKAGE_WPA_SUPPLICANT_NL80211` and
  `BR2_PACKAGE_WPA_SUPPLICANT_AP_SUPPORT`.
- **Tools to look and to measure:** `BR2_PACKAGE_IW` and
  `BR2_PACKAGE_IPERF3`.

Then, with the hotspot's configuration in `ap.conf`:

```sh
for m in libarc4 cfg80211 mac80211 r8723bs; do insmod /oem/usr/ko/$m.ko; done
ifconfig wlan0 192.168.4.1 netmask 255.255.255.0 up
wpa_supplicant -B -i wlan0 -c ap.conf
```

and a DHCP server on `wlan0`; busybox's `udhcpd` does.

```
ctrl_interface=/var/run/wpa_supplicant
network={
	ssid="your-name"
	mode=2
	frequency=2437
	key_mgmt=WPA-PSK
	proto=RSN
	pairwise=CCMP
	group=CCMP
	psk="your-password"
	wps_disabled=1
}
```

The last line is the subject of this post. Without it everything below
happens.

## What you see without it

| Test | Result |
|---|---|
| Phone joins, pings every 0.2 s for 2 minutes | 600 of 600 answered |
| UDP board to phone at 1, 5, 10, 20, 30 Mbit/s, 30 s each | all delivered, 0.0 % lost |
| UDP board to phone, 45 Mbit/s offered | 35 to 41 Mbit/s for 10 s, then the phone drops |
| TCP phone to board | 33 to 37 Mbit/s, stalls of 2 to 4 s, sometimes a drop |
| TCP board to phone | 2 or 3 s at 27 Mbit/s, then 7 or 8 s of nothing, then a drop |
| Linux workstation joins | beacon loss 2 s later; drops every 10 to 25 s, idle |

Each row alone points somewhere else: a weak antenna, heat, interference, a
bad card. Together they do not. A radio that carries 30 Mbit/s of UDP for 30
seconds without losing a packet is not short of signal or power.

## Method

**Measure each direction, with UDP below capacity as well as TCP.** UDP at a
fixed rate tests the radio; TCP tests the radio and everything that reacts to
a pause. Here they disagreed, which took the radio off the list.

**Use two clients of different make.** The phone held on for minutes and the
workstation for seconds. A fault that only one client tolerates is a fault in
what both receive.

**Read the client's log.** The board's log has one line for all of this:
`ap recv deauth reason code(4)`. The clients say why they left.

**Ask whether the beacons are on the air.** It is one command on a rooted
phone, below, and it needs a second hotspot as a control.

**Change one thing at a time, and keep the list.** Ours is under Traps, so
that you need not repeat it.

**When the hardware looks right, find the function that should have run.**
Registers said the chip was set up to beacon. A print in one function said
it had never been given a beacon.

## How to tell that beacons are missing

A passive scan sends nothing and listens on one channel for about a beacon
interval, so a hotspot that beacons is heard nearly every time. On the phone,
not joined to the hotspot, as root:

```sh
iw dev wlan0 scan freq 2437 flush passive | grep '^BSS'
```

Repeated 40 times this heard the board 0 times. The same on channel 1 heard a
router in the room 36 times in 40. An active scan, without `passive`, found
the board every time: it answers when asked.

A Linux client says it in its own words. In the journal of `wpa_supplicant`:

```
wlp2s0: CTRL-EVENT-BEACON-LOSS
wlp2s0: CTRL-EVENT-DISCONNECTED bssid=04:4a:69:xx:xx:xx reason=4 locally_generated=1
```

and `iw dev wlp2s0 station dump` has a `beacon loss` count.

The phone's wifi driver logs a heartbeat failure when beacons stop, asks the
hotspot directly, and stays if it is answered:

```
lim_handle_heart_beat_failure: 491: Heartbeat Failure
lim_process_probe_rsp_frame: 206: Recved Probe Resp from AP,AP-alive
lim_tear_down_link_with_ap: 377: No ProbeRsp from AP after HB failure. Tearing down link
```

That is why the phone held on while idle and dropped when the board was too
busy sending to answer in time. It is also why TCP from the board suffered
most: a client that saves power sleeps between beacons and learns from the
beacon that frames are waiting for it. With the phone's power saving turned
off the drops stopped and the stalls shrank from 7 s to 1 or 2.

## Why: the driver waits for a second call that never comes

`start_bss_network` in
[`sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c)
sets the flag that lets beacons start only when the beacon has no WPS
element in it:

```c
	/* check if there is wps ie, */
	/* if there is wpsie in beacon, the hostapd will update beacon twice when stating hostapd, */
	/* and at first time the security ie (RSN/WPA IE) will not include in beacon. */
	if (!rtw_get_wps_ie(pnetwork->IEs + _FIXED_IE_LENGTH_,
			    pnetwork->IELength - _FIXED_IE_LENGTH_, NULL, NULL))
		pmlmeext->bstart_bss = true;
```

Further down, the beacon is handed to the chip only `if
(pmlmeext->bstart_bss)`, and `update_beacon` in the same file returns at once
without it. The one other place that sets the flag is `rtw_set_wps_beacon` in
[`sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_linux.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_linux.c),
reached through a private ioctl, `RTL871X_HOSTAPD_SET_WPS_BEACON`.

Our reading of it: the driver was written for a hostapd that spoke that
private interface and, with WPS on, set the beacon in two steps. The driver
held the first, incomplete beacon back until the second call. A hotspot
started today goes through `cfg80211_rtw_start_ap` in
[`sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_cfg80211.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_cfg80211.c),
which gives the whole beacon at once, WPS element included, and makes no
second call. The driver waits for ever.

Nobody asked for WPS. Buildroot's AP option turns on `CONFIG_P2P` in
wpa_supplicant as well as `CONFIG_AP`, and wpa_supplicant's own Makefile sets
`CONFIG_WPS=y` under `CONFIG_P2P`. Built that way, its AP mode enables WPS
for any WPA2 network with CCMP unless the network says `wps_disabled`: the
block under "Enable WPS by default" in `wpa_supplicant_conf_ap`, in its
`ap.c`. Buildroot's own WPS option stays off the whole time.

## The fix

`wps_disabled=1` in the network block. Nothing is rebuilt. What is lost is
joining by a button or a PIN; joining with the password is unchanged.

| Hotspot, link 72.2 Mbit/s, signal -42 to -46 dBm | Without | With `wps_disabled=1` |
|---|---|---|
| Passive scans that hear a beacon | 0 of 40 | 14 of 15 |
| Workstation stays joined | drops every 10 to 25 s | 111 s, beacon loss 0 |
| TCP phone to board | 33 to 37 Mbit/s, stalls, drops | 42 Mbit/s median over 120 s |
| UDP board to phone, 45 Mbit/s offered | link lost after 13 s | 45 Mbit/s for 30 s |
| TCP board to workstation, over ssh | could not hold the link | 36 Mbit/s, the same every second |
| TCP board to phone | bursts, then a drop | about 14 Mbit/s, dips of 1 s |

The last row is the same with the phone's power saving on or off, and the
workstation gets 36 Mbit/s in that direction, so it looks like this phone's
side. It was not looked into.

As a client of the phone's own hotspot the board never had the problem, since
a client sends no beacons: TCP about 19 Mbit/s out and 21 in, 2 minutes each
without a drop.

## Looking inside one module

The driver can be rebuilt alone, outside the kernel tree, in under a minute.
With the SDK's cross compiler on `PATH`:

```sh
cp -r sysdrv/source/kernel/drivers/staging/rtl8723bs /tmp/r8723bs
cd /tmp/r8723bs
make -C /path/to/sdk/sysdrv/source/objs_kernel M=$PWD ARCH=arm \
    CROSS_COMPILE=arm-rockchip830-linux-uclibcgnueabihf- \
    EXTRA_CFLAGS="-I$PWD/include -I$PWD/hal" modules
```

The driver's Makefile gives its include paths relative to the kernel tree,
hence `EXTRA_CFLAGS`. Copy `r8723bs.ko` to the board, `rmmod r8723bs`, and
`insmod` the new one.

We added a print to `send_beacon` in
[`sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_mlme_ext.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_mlme_ext.c)
and a dump of the beacon registers every 10 s. Without the fix the registers
were those of a hotspot: beacon function on (`REG_BCN_CTRL` 0x0e), beacon
queue on, interval 100, the chip in AP mode, its clock running. `send_beacon`
printed nothing; it was never called. With the fix it printed at once and the
phone heard 15 beacons in 15 scans.

## What upstream did

Nothing, and then everything. The check is unchanged in the mainline kernel
from v5.10 to v7.3. On 2026-10-08 mainline removed the staging driver
altogether (commit c520f3af7df4, "staging: rtl8723bs: remove the obsolete
driver"), because the maintained Realtek driver, rtw88, now handles this
chip. That driver is for kernels far newer than the SDK's, so there is no
patch to take.

The SDK's kernel has a second driver for the chip, Realtek's own from 2018,
under
[`sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/rtl8723bs`](https://github.com/LuckfoxTECH/luckfox-pico/tree/main/sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/rtl8723bs).
It is not a way out. The `Makefile` one level up does not build it, and built
by hand against this kernel it stops on about 20 kinds of error: timers, file
reading, several cfg80211 callbacks, the proc interface. It also calls
Rockchip's wifi power functions, which this kernel does not have.

## Driving the clients from a script

Every number here came from scripts on one machine, with nobody touching the
phone. What that took:

**A rooted Android phone over adb.** Android's own `cmd wifi` does the
joining and needs no screen. Run these as root; without it,
`connect-network` threw an exception here.

```sh
cmd wifi connect-network your-name wpa2 your-password
cmd wifi status
cmd wifi list-networks
cmd wifi forget-network 3                                # an id from the list
cmd wifi start-softap phone-ap wpa2 your-password -b 2   # the phone as hotspot, 2.4 GHz
cmd wifi stop-softap
cmd wifi set-wifi-enabled disabled
iw dev wlan0 set power_save off
```

Whether `iw` and `iperf3` are on the phone depends on its system; ours, a
community build of Android 14, had both. The reason for a drop is in the
phone's own log, `logcat -b all` and `dmesg` as root, in lines from its wifi
driver. Its clock was 8 minutes off the board's: compare the clocks before
lining two logs up.

**A Linux workstation's own card as the second client, with its wired network
left alone:**

```sh
nmcli radio wifi on
nmcli con add type wifi ifname wlp2s0 con-name bench ssid your-name \
    wifi-sec.key-mgmt wpa-psk wifi-sec.psk your-password \
    ipv4.never-default yes ipv6.method disabled connection.autoconnect no
nmcli con up bench
iw event -t                           # joins, drops and their reasons, as they happen
iw dev wlp2s0 station dump            # signal, rates, beacon loss
nmcli con delete bench
nmcli radio wifi off
```

`never-default` keeps the default route on the wire. Turning the radio on
lets the machine join a network it has saved before `con up` moves it; ours
did, for a second. None of the lines above needed root.

**No iperf3 on the workstation: ssh is a TCP stream.** `ssh root@192.168.4.1
'dd if=/dev/zero bs=64k count=3000'`, piped into anything that counts bytes
each second. The board encrypts what it sends, so read the rate as a lower
bound.

**Count stalls, not averages.** `iperf3 -J -i 1` gives a rate for every
second. We counted the seconds under a quarter of the median, and the runs of
them. An average hides a link that is perfect for 3 s and dead for 7.

**Watch the board during a stall.** Once a second, the interface's counters
in `/sys/class/net/wlan0/statistics` and the SDIO controller's interrupt
count in `/proc/interrupts`. During a stall here all of them stood still:
nothing sent, nothing received, no interrupts, against 20 to 60 thousand
interrupts a second while data flowed.

Three ways our own scripts misled us:

- `ssh board "echo $(some command)"` runs the command on the machine you type
  on. Use single quotes.
- `setsid ssh ...`, used to keep ssh away from the terminal, returned before
  ssh had printed anything. `setsid -w` waits.
- `pkill -f pattern`, in a command line that contains the pattern, kills the
  shell running it.

## Traps

- **A phone that stays joined proves nothing about beacons.** Ours stayed for
  minutes by asking.
- **Not the cause, each tried without effect:** another channel; the driver's
  `rtw_btcoex_enable=0`; `rtw_power_mgnt=0 rtw_ips_mode=0`; `rtw_ant_num`;
  the CPU's governor; a fan on the board, after one part on the card felt
  hot; a router 2 to 3 m away on channel 1 at -26 dBm.
- **Buildroot does not rebuild wpa_supplicant when its options change.** The
  old binary says `AP mode support not included in the build`. Run `make
  wpa_supplicant-dirclean` in the buildroot directory, then build.
- **The firmware's name.** Without the link the driver finds no firmware.
- **Two DHCP clients on `wlan0`.** If the image runs dhcpcd, it takes the
  interface too. `denyinterfaces wlan0` in `dhcpcd.conf`.
- **The driver reports little.** `iw dev wlan0 info` on the board shows no
  channel, and `station dump` only the signal. Measure from the client.

## Checks

- The passive scan hears the board nearly every time.
- A Linux client, a minute after joining, has `beacon loss: 0`.
- TCP each way for 2 minutes without a drop.
- UDP offered above what the link carries does not lose the link.

All done here, with the fix. Not done: a run of hours; more than one client
at a time; any distance beyond a desk; changing the driver instead of the
configuration; the hotspot of a second board that was tested earlier without
the fix. Not looked into: why TCP to this phone is 14 Mbit/s when UDP is 45;
why `wlan0` on the board counts more received packets as dropped than it
counts received; why the part on the card runs hot.
