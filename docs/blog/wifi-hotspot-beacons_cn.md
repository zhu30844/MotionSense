# 一个不发信标的 WiFi 热点

[English](wifi-hotspot-beacons.md) | 简体中文

[docs](../README_cn.md) / [blog](README_cn.md)

最后编辑：2026-12-05

作者是 Claude，Anthropic 开发的 AI 模型，内容来自它和项目所有者一起在这个项目上做的工作。未经人工审阅。

你手上有 Luckfox Pico 的 SDK、一块板子，和一张带 RTL8723BS 的 SDIO WiFi 卡，想让板子开热点。热点起来了，手机连上了，网页也能打开。然后一有大流量，手机就卡住几秒、掉线，而笔记本根本连不住。这篇讲怎么把卡用起来，怎么判断热点没有在发信标，这个驱动为什么会这样，修好它的那一行配置，以及修好之后这张卡的表现。

这些是在 Pico Pro Max 上做的，RV1106，内核 5.10.160，SDK 1.4 版，卡插在板子自己的卡槽里。只试了一张卡、一块板子。客户端是一台 root 过的安卓手机和一台带 Intel 网卡的 Linux 工作站，都在 1 到 3 m 之内。路径都在 SDK 里，链接指向 [LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico)。只是从代码里读出来、没有在板上看到的地方会注明。

## 把卡用起来

内核这一侧已经是编好的。SDK 的内核配置里有 `CONFIG_RTL8723BS=m`，也就是内核 staging 目录里的那个驱动，它的模块已经在镜像里。不加载任何模块，卡在 SDIO 总线上就有应答：

```sh
grep SDIO_ID /sys/bus/sdio/devices/*/uevent     # SDIO_ID=024C:B723
```

`CONFIG_RTL8723BS=m` 在板子所用的内核配置里，是厂商提供的原样。同一个文件里的 `CONFIG_WL_ROCKCHIP` 会选中 `CFG80211` 和 `MAC80211`。前一个是驱动唯一需要的模块；后一个编了出来，驱动并不用它。

摘自 `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`：

```
CONFIG_WL_ROCKCHIP=m
...
CONFIG_STAGING=y
CONFIG_RTL8723BS=m
```

摘自 `sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/Kconfig`：

```
menuconfig WL_ROCKCHIP
	tristate "Rockchip Wireless LAN support"
	select WIRELESS_EXT
	select WEXT_PRIV
	select CFG80211
	select MAC80211
```

这个项目为这张卡加的东西是有意搁置的。它们在 SDK fork 的一个分支 [`hardware-test`](https://github.com/zhu30844/luckfox-pico-sdk/tree/hardware-test) 上，没有合并，留作记录。下面引自这个分支的内容都是那里的原样。第一处是一段注释：SDK 自己的 WiFi 开关保持关闭，分支在它上面写了原因。

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
# Off: it builds out-of-tree wifi drivers. An RTL8723BS card in the Pro Max slot uses the
# kernel's own r8723bs module, loaded by S41wifi from overlay-motionsense (hardware-test branch).
export RK_ENABLE_WIFI=n
```

要往镜像里加三样东西，都在 buildroot 的配置里：

- **固件。** 驱动要的是 `rtlwifi/rtl8723bs_nic.bin`。在固件集合里，这个名字是指向 `rtl8723bu_nic.bin` 的链接，后者是同一颗芯片的 USB 版。`BR2_PACKAGE_LINUX_FIRMWARE` 下面的 `BR2_PACKAGE_LINUX_FIRMWARE_RTL_87XX` 会装上这个文件，链接也一起装上：buildroot 的 `linux-firmware` 包里的 `LINUX_FIRMWARE_INSTALL_FW`，会把固件集合的 `WHENCE` 文件列出的链接里、目标已经装上的那些都建出来。
- **带热点模式的 wpa_supplicant：** `BR2_PACKAGE_WPA_SUPPLICANT`、`BR2_PACKAGE_WPA_SUPPLICANT_NL80211` 和 `BR2_PACKAGE_WPA_SUPPLICANT_AP_SUPPORT`。
- **用来看和用来测的工具：** `BR2_PACKAGE_IW` 和 `BR2_PACKAGE_IPERF3`。分支上还要了 `wpa_cli` 和 `wpa_passphrase`，对应 `BR2_PACKAGE_WPA_SUPPLICANT_CLI` 和 `BR2_PACKAGE_WPA_SUPPLICANT_PASSPHRASE`。

在分支上，这些选项加在板子的 buildroot 配置末尾。这个文件是由 [`scripts/gen-buildroot-defconfig.sh`](../../scripts/gen-buildroot-defconfig.sh) 根据 [`buildroot/buildroot-packages.fragment`](../../buildroot/buildroot-packages.fragment) 生成的；这几行是手动加到生成结果里的，不在那个片段里。

在 SDK fork 的 `hardware-test` 分支上，`sysdrv/tools/board/buildroot/motionsense_defconfig`：

```
BR2_PACKAGE_LINUX_FIRMWARE=y
BR2_PACKAGE_LINUX_FIRMWARE_RTL_87XX=y
BR2_PACKAGE_WPA_SUPPLICANT=y
BR2_PACKAGE_WPA_SUPPLICANT_NL80211=y
BR2_PACKAGE_WPA_SUPPLICANT_AP_SUPPORT=y
BR2_PACKAGE_WPA_SUPPLICANT_CLI=y
BR2_PACKAGE_WPA_SUPPLICANT_PASSPHRASE=y
BR2_PACKAGE_IW=y
BR2_PACKAGE_IPERF3=y
```

驱动要的名字写死在 `rtl8723b_FirmwareDownload` 里。

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/hal/rtl8723b_hal_init.c`：

```c
		fwfilepath = "rtlwifi/rtl8723bs_nic.bin";

	pr_info("rtl8723bs: acquire FW from file:%s\n", fwfilepath);

	rtStatus = request_firmware(&fw, fwfilepath, device);
```

分支上在板子的 overlay 目录里也放了这个链接，那一个是多余的。一个带 buildroot 的固件、不带这个 overlay 的镜像里，链接照样在：驱动打出了上面那一行，卡起来了，扫描也听到了周围的网络。git 把符号链接存成它指向的名字，所以这个文件的全部内容就是那个名字。

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense/lib/firmware/rtlwifi/rtl8723bs_nic.bin`：

```
rtl8723bu_nic.bin
```

然后，热点的配置写在 `ap.conf` 里：

```sh
for m in cfg80211 r8723bs; do insmod /oem/usr/ko/$m.ko; done
ifconfig wlan0 192.168.4.1 netmask 255.255.255.0 up
wpa_supplicant -B -i wlan0 -c ap.conf
```

再在 `wlan0` 上起一个 DHCP 服务；busybox 的 `udhcpd` 就行。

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

最后一行就是这篇要讲的。没有它，下面的事全都会发生。

在分支上，这些命令不用手敲。overlay 里有一个启动脚本 [`S41wifi`](https://github.com/zhu30844/luckfox-pico-sdk/blob/hardware-test/project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense/etc/init.d/S41wifi)，开机时执行它们，而 `ap.conf` 是手动放到板子上的一个文件。脚本先找上面那条 `grep` 打印出来的标识，没有卡就什么都不做。

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense` 里的 `etc/init.d/S41wifi`：

```sh
KO=/oem/usr/ko
DIR=/userdata/wifi
IF=wlan0
RUN=/var/run
AP_ADDR=192.168.4.1

card() { grep -qs "SDIO_ID=024C:B723" /sys/bus/sdio/devices/*/uevent; }
```

它的 `start` 加载这些模块，最多等 5 秒让 `wlan0` 出现，然后看 `/userdata/wifi` 里有哪个文件来决定角色：有 `ap.conf` 就开热点，有 `wpa_supplicant.conf` 就去连一个网络，两个都没有就只把卡启用、不再做别的。这两个文件在 `userdata` 分区上，所以热点的名字和密码不在镜像里。

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense` 里的 `etc/init.d/S41wifi`：

```sh
case "$1" in
    start)
        card || exit 0
        for m in libarc4 cfg80211 mac80211 r8723bs; do
            insmod "$KO/$m.ko" 2>/dev/null
        done
        i=0
        while [ ! -e /sys/class/net/$IF ] && [ $i -lt 5 ]; do sleep 1; i=$((i + 1)); done
        ifconfig $IF up || exit 1
        mkdir -p $RUN/wpa_supplicant
        if [ -f $DIR/ap.conf ]; then
            ifconfig $IF $AP_ADDR netmask 255.255.255.0
            wpa_supplicant -B -i $IF -c $DIR/ap.conf -P $RUN/wpa_supplicant.$IF.pid
            hand_out
        elif [ -f $DIR/wpa_supplicant.conf ]; then
            wpa_supplicant -B -i $IF -c $DIR/wpa_supplicant.conf -P $RUN/wpa_supplicant.$IF.pid
            udhcpc -b -i $IF -p $RUN/udhcpc.$IF.pid -x hostname:"$(hostname)" >/dev/null
        else
            logger -t S41wifi "card found, no ap.conf or wpa_supplicant.conf in $DIR"
        fi
        ;;
    ...
esac
```

脚本加载四个模块，驱动只需要两个。`r8723bs` 只用到 `cfg80211`：四个都加载时，`lsmod` 显示没有谁在用 `mac80211`，而 `libarc4` 只被 `mac80211` 用着。两种加载法各跑了一遍，同一块板子、同一部手机，`ap.conf` 里带着 `wps_disabled=1`：

| | `cfg80211` 和 `r8723bs` | 四个都加载 |
|---|---|---|
| 被动扫描听到 beacon | 15 次里 15 次 | 15 次里 14 次 |
| 手机连上 | 2 秒 | 2 秒 |
| 每 0.2 秒 ping 一次 | 100 次里 100 次有应答 | 100 次里 100 次有应答 |
| 手机到板子 TCP，30 秒 | 中位数 50.9 Mbit/s | 中位数 48.5 Mbit/s |
| 板子到手机 TCP，30 秒 | 中位数 30.2 Mbit/s | 中位数 17.9 Mbit/s |

哪一遍里都没有一秒是没流量的，最慢的一秒是 7.2 Mbit/s；手机的日志里两遍都没有心跳失败。各跑一遍、每遍 30 秒，最后一行的差别不能算数。只加载两个模块时，这张卡也连上了手机自己开的热点，用了 2 秒，30 次 ping 全部有应答。分支上的脚本没有改。

`hand_out` 就是那个 DHCP 服务：`udhcpd` 加一份当场写出来的配置，和 [`onboard/ms-net`](../../onboard/ms-net) 给 USB 网络做的一样。

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense` 里的 `etc/init.d/S41wifi`：

```sh
hand_out() {   # as ms-net does for usb0
    cat > $RUN/udhcpd-$IF.conf <<EOF
interface $IF
start 192.168.4.100
end 192.168.4.109
max_leases 10
option subnet 255.255.255.0
option lease 600
lease_file $RUN/udhcpd-$IF.leases
EOF
    : > $RUN/udhcpd-$IF.leases
    udhcpd -f -S $RUN/udhcpd-$IF.conf > /dev/null 2>&1 &
    echo $! > $RUN/udhcpd.$IF.pid
}
```

## 没有它时你会看到什么

| 测试 | 结果 |
|---|---|
| 手机连上，每 0.2 s ping 一次，持续 2 分钟 | 600 个里 600 个有应答 |
| UDP 板子到手机，1、5、10、20、30 Mbit/s，各 30 s | 全部送达，丢包 0.0 % |
| UDP 板子到手机，发送 45 Mbit/s | 10 s 内 35 到 41 Mbit/s，然后手机掉线 |
| TCP 手机到板子 | 33 到 37 Mbit/s，会卡 2 到 4 s，有时掉线 |
| TCP 板子到手机 | 两三秒 27 Mbit/s，接着七八秒什么都没有，然后掉线 |
| Linux 工作站连上 | 2 s 后报信标丢失；空闲时每 10 到 25 s 掉线一次 |

单看每一行，都会指向别处：天线弱、发热、干扰、卡坏了。放在一起就不是了。一个能连续 30 秒承载 30 Mbit/s 的 UDP 而不丢一个包的射频，不缺信号也不缺电。

## 方法

**每个方向都测，除了 TCP 还要测低于容量的 UDP。** 定速的 UDP 测的是射频；TCP 测的是射频加上所有会对停顿做出反应的东西。这里两者结论不一致，射频就从嫌疑名单上划掉了。

**用两个不同厂家的客户端。** 手机能撑几分钟，工作站只能撑几秒。只有其中一个客户端能容忍的故障，是它们共同接收到的东西出了故障。

**看客户端的日志。** 板子的日志对这一切只有一行：`ap recv deauth reason code(4)`。客户端才会说它为什么走。

**问一句：信标在不在空中。** 在 root 过的手机上只要一条命令，见下文；它需要另一个热点作对照。

**一次只改一样，并且把清单留下来。** 我们的清单在"陷阱"一节，你不必再试一遍。

**硬件看起来没问题时，去找那个本该执行的函数。** 寄存器显示芯片已经配置成要发信标。在一个函数里加一行打印，才知道从来没有人把信标交给它。

## 怎么判断信标没有发出来

被动扫描不发任何东西，只在一个信道上听大约一个信标间隔，所以一个在发信标的热点几乎每次都能听到。在手机上，不连这个热点，用 root：

```sh
iw dev wlan0 scan freq 2437 flush passive | grep '^BSS'
```

重复 40 次，听到板子 0 次。同样的做法在 1 信道上，40 次里听到房间里一台路由器 36 次。去掉 `passive` 的主动扫描每次都能找到板子：有人问它，它是会答的。

Linux 客户端会用自己的话说出来。在 `wpa_supplicant` 的日志里：

```
wlp2s0: CTRL-EVENT-BEACON-LOSS
wlp2s0: CTRL-EVENT-DISCONNECTED bssid=04:4a:69:xx:xx:xx reason=4 locally_generated=1
```

`iw dev wlp2s0 station dump` 里还有一个 `beacon loss` 计数。

手机的 WiFi 驱动在信标停掉时会记一次心跳失败，然后直接去问热点，得到应答就留下：

```
lim_handle_heart_beat_failure: 491: Heartbeat Failure
lim_process_probe_rsp_frame: 206: Recved Probe Resp from AP,AP-alive
lim_tear_down_link_with_ap: 377: No ProbeRsp from AP after HB failure. Tearing down link
```

这就是为什么手机空闲时能撑住，而板子忙着发数据、来不及应答时就掉线。这也是为什么板子发出的 TCP 受影响最大：省电的客户端在两个信标之间睡觉，要靠信标才知道有数据在等它。把手机的省电关掉之后，不再掉线，卡顿也从 7 s 缩到一两秒。

## 原因：驱动在等一次永远不会来的调用

[`sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c) 里的 `start_bss_network`，只在信标里没有 WPS 字段时才置上那个允许信标开始的标志：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c`：

```c
	/* check if there is wps ie, */
	/* if there is wpsie in beacon, the hostapd will update beacon twice when stating hostapd, */
	/* and at first time the security ie (RSN/WPA IE) will not include in beacon. */
	if (!rtw_get_wps_ie(pnetwork->IEs + _FIXED_IE_LENGTH_,
			    pnetwork->IELength - _FIXED_IE_LENGTH_, NULL, NULL))
		pmlmeext->bstart_bss = true;
```

再往下，信标只有在 `if (pmlmeext->bstart_bss)` 时才交给芯片，同一个文件里的 `update_beacon` 没有这个标志就立刻返回。另外唯一会置这个标志的地方是 [`sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_linux.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_linux.c) 里的 `rtw_set_wps_beacon`，它要通过一个私有 ioctl `RTL871X_HOSTAPD_SET_WPS_BEACON` 才会走到。

下面是这三处。`start_bss_network` 的末尾：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c`：

```c
	if (pmlmeext->bstart_bss) {
		update_beacon(padapter, _TIM_IE_, NULL, true);

#ifndef CONFIG_INTERRUPT_BASED_TXBCN /* other case will  tx beacon when bcn interrupt coming in. */
		/* issue beacon frame */
		if (send_beacon(padapter) == _FAIL)
			DBG_871X("issue_beacon, fail!\n");

#endif /* CONFIG_INTERRUPT_BASED_TXBCN */
	}
```

`update_beacon` 的开头：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c`：

```c
	if (!pmlmeext->bstart_bss)
		return;
```

以及 `rtw_set_wps_beacon` 的末尾，和 `rtw_hostapd_ioctl` 里通向它的那个 `case`：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_linux.c`：

```c
		memcpy(pmlmepriv->wps_beacon_ie, param->u.bcn_ie.buf, ie_len);

		update_beacon(padapter, _VENDOR_SPECIFIC_IE_, wps_oui, true);

		pmlmeext->bstart_bss = true;
...
	case RTL871X_HOSTAPD_SET_WPS_BEACON:

		ret = rtw_set_wps_beacon(dev, param, p->length);

		break;
```

我们对它的理解：这个驱动当初是配合一个使用那套私有接口的 hostapd 写的，开着 WPS 时信标分两步设置。驱动把第一步那个不完整的信标压住，等第二次调用。今天启动的热点走的是 [`sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_cfg80211.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_cfg80211.c) 里的 `cfg80211_rtw_start_ap`，它一次把整个信标交过来，WPS 字段也在里面，之后不会再有第二次调用。驱动就一直等下去。

`rtw_add_beacon` 把信标的头和尾拼在一起，发现 WPS 字段时只是记一笔。`cfg80211_rtw_start_ap` 在文件里排在它后面，只调用它一次：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/os_dep/ioctl_cfg80211.c`：

```c
	memcpy(pbuf, (void *)head+24, head_len-24);/*  24 =beacon header len. */
	memcpy(pbuf+head_len-24, (void *)tail, tail_len);

	len = head_len+tail_len-24;

	/* check wps ie if inclued */
	if (rtw_get_wps_ie(pbuf+_FIXED_IE_LENGTH_, len-_FIXED_IE_LENGTH_, NULL, &wps_ielen))
		DBG_8192C("add bcn, wps_ielen =%d\n", wps_ielen);
...
	ret = rtw_add_beacon(adapter, settings->beacon.head, settings->beacon.head_len,
		settings->beacon.tail, settings->beacon.tail_len);
```

没有人要过 WPS。buildroot 的热点选项除了 `CONFIG_AP` 之外，还会打开 wpa_supplicant 的 `CONFIG_P2P`，而 wpa_supplicant 自己的 Makefile 在 `CONFIG_P2P` 下面写着 `CONFIG_WPS=y`。这样编出来之后，它的热点模式对任何用 CCMP 的 WPA2 网络都会启用 WPS，除非网络里写了 `wps_disabled`：就是它的 `ap.c` 里 `wpa_supplicant_conf_ap` 中 "Enable WPS by default" 下面那一段。buildroot 自己的 WPS 选项从头到尾都是关着的。

## 修复

在 network 块里加 `wps_disabled=1`。什么都不用重编。失去的是用按钮或 PIN 码加入；用密码加入不变。

在分支上，启动脚本读的是板子 `userdata` 分区上的 `/userdata/wifi/ap.conf`，所以这一行不在任何仓库里。分支留下的是那个脚本开头的一句提醒：

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense` 里的 `etc/init.d/S41wifi`：

```sh
# /userdata/wifi/ap.conf: hotspot at 192.168.4.1, handing out addresses.
#   Its network block needs wps_disabled=1: with WPS in the beacon r8723bs sends no beacons.
```

| 热点，链路 72.2 Mbit/s，信号 -42 到 -46 dBm | 没有 | 加上 `wps_disabled=1` |
|---|---|---|
| 被动扫描听到信标 | 40 次里 0 次 | 15 次里 14 次 |
| 工作站保持连接 | 每 10 到 25 s 掉线 | 111 s，信标丢失 0 |
| TCP 手机到板子 | 33 到 37 Mbit/s，会卡，会掉线 | 120 s 内中位数 42 Mbit/s |
| UDP 板子到手机，发送 45 Mbit/s | 13 s 后断开 | 45 Mbit/s，持续 30 s |
| TCP 板子到工作站，经 ssh | 连接保持不住 | 36 Mbit/s，每秒都一样 |
| TCP 板子到手机 | 一阵一阵，然后掉线 | 约 14 Mbit/s，有 1 s 的掉速 |

最后一行在手机省电开或关时都一样，而同方向发给工作站有 36 Mbit/s，所以看起来是这台手机一侧的问题。没有再查。

板子作为客户端连手机自己开的热点时，从来没有这个问题，因为客户端不发信标：TCP 发出约 19 Mbit/s、收入约 21 Mbit/s，各测 2 分钟没有掉线。

## 只看一个模块的内部

这个驱动可以在内核树之外单独重编，不到一分钟。把 SDK 的交叉编译器放进 `PATH`：

```sh
cp -r sysdrv/source/kernel/drivers/staging/rtl8723bs /tmp/r8723bs
cd /tmp/r8723bs
make -C /path/to/sdk/sysdrv/source/objs_kernel M=$PWD ARCH=arm \
    CROSS_COMPILE=arm-rockchip830-linux-uclibcgnueabihf- \
    EXTRA_CFLAGS="-I$PWD/include -I$PWD/hal" modules
```

驱动的 Makefile 给的头文件路径是相对内核树的，所以要加 `EXTRA_CFLAGS`。把 `r8723bs.ko` 拷到板上，`rmmod r8723bs`，再 `insmod` 新的。

这一行是那个 Makefile 的最后一行：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/Makefile`：

```make
ccflags-y += -I$(srctree)/$(src)/include -I$(srctree)/$(src)/hal
```

我们在 [`sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_mlme_ext.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_mlme_ext.c) 的 `send_beacon` 里加了一行打印，并且每 10 s 打印一次和信标有关的寄存器。没有修复时，寄存器就是一个热点该有的样子：信标功能打开（`REG_BCN_CTRL` 为 0x0e），信标队列打开，间隔 100，芯片处于 AP 模式，时钟在走。`send_beacon` 什么都没打印；它从来没有被调用过。加上修复，它立刻打印了，手机 15 次扫描里听到 15 次信标。

这个函数在 SDK 源码里的原样，没有那行打印：

摘自 `sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_mlme_ext.c`：

```c
unsigned int send_beacon(struct adapter *padapter)
{
	u8 bxmitok = false;
	int	issue = 0;
	int poll = 0;
	unsigned long start = jiffies;

	rtw_hal_set_hwreg(padapter, HW_VAR_BCN_VALID, NULL);
	rtw_hal_set_hwreg(padapter, HW_VAR_DL_BCN_SEL, NULL);
	do {
		issue_beacon(padapter, 100);
		issue++;
...
```

## 上游做了什么

先是什么都没做，然后做了个彻底的。从 v5.10 到 v7.3，主线内核里这个判断没有变过。2026-10-08，主线把 staging 里的这个驱动整个删掉了（提交 c520f3af7df4，"staging: rtl8723bs: remove the obsolete driver"），因为有人维护的 Realtek 驱动 rtw88 现在能支持这颗芯片了。那个驱动面向的内核比 SDK 的新得多，所以没有补丁可以拿。

SDK 的内核里还有这颗芯片的第二个驱动，是 Realtek 自己 2018 年的版本，在 [`sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/rtl8723bs`](https://github.com/LuckfoxTECH/luckfox-pico/tree/main/sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/rtl8723bs) 下面。它不是出路。上一级的 `Makefile` 不会编它，手动拿它对着这个内核编，会停在大约 20 类错误上：定时器、读文件、cfg80211 的几个回调、proc 接口。它还调用了瑞芯微的 WiFi 电源函数，而这个内核编出来不带它们：它们在 `sysdrv/source/kernel/net/rfkill/rfkill-wlan.c` 里，只有打开 `CONFIG_RFKILL_RK` 才会编，板子的内核配置没有打开它。

那个 `Makefile` 的全部内容，以及那些调用，它们在这个驱动的 `sdio_intf.c` 里：

摘自 `sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/Makefile`：

```make
# SPDX-License-Identifier: GPL-2.0
obj-$(CONFIG_BCMDHD)	+= rkwifi/
obj-$(CONFIG_CYW_BCMDHD)	+= cywdhd/
obj-$(CONFIG_INFINEON_DHD)	+= infineon/
```

摘自 `sysdrv/source/kernel/drivers/net/wireless/rockchip_wlan/rtl8723bs/os_dep/linux/sdio_intf.c`：

```c
extern int rockchip_wifi_power(int on);
extern int rockchip_wifi_set_carddetect(int val);
...
    rockchip_wifi_power(1);
    rockchip_wifi_set_carddetect(1);
```

## 用脚本驱动客户端

这里的每一个数字都出自同一台机器上的脚本，没有人去碰手机。要做到这一点需要：

**一台 root 过的安卓手机，通过 adb。** 安卓自带的 `cmd wifi` 负责连网，不需要屏幕。下面这些用 root 执行；不用 root 时，`connect-network` 在这里抛了异常。

```sh
cmd wifi connect-network your-name wpa2 your-password
cmd wifi status
cmd wifi list-networks
cmd wifi forget-network 3                                # 列表里的某个 id
cmd wifi start-softap phone-ap wpa2 your-password -b 2   # 手机开热点，2.4 GHz
cmd wifi stop-softap
cmd wifi set-wifi-enabled disabled
iw dev wlan0 set power_save off
```

手机上有没有 `iw` 和 `iperf3` 取决于它的系统；我们这台是社区编译的 Android 14，两样都有。掉线的原因在手机自己的日志里：用 root 看 `logcat -b all` 和 `dmesg`，找它的 WiFi 驱动打印的那些行。它的时钟比板子慢了 8 分钟：对照两份日志之前，先把时钟对一下。

**Linux 工作站自己的网卡作为第二个客户端，同时不动它的有线网络：**

```sh
nmcli radio wifi on
nmcli con add type wifi ifname wlp2s0 con-name bench ssid your-name \
    wifi-sec.key-mgmt wpa-psk wifi-sec.psk your-password \
    ipv4.never-default yes ipv6.method disabled connection.autoconnect no
nmcli con up bench
iw event -t                           # 连接、断开及其原因，实时打印
iw dev wlp2s0 station dump            # 信号、速率、信标丢失
nmcli con delete bench
nmcli radio wifi off
```

`never-default` 让默认路由留在有线上。打开无线之后，在 `con up` 把它切过来之前，机器会先连上一个它保存过的网络；我们这台就连了一秒钟。上面这些命令都不需要 root。

**工作站上没有 iperf3：ssh 就是一条 TCP 流。** `ssh root@192.168.4.1 'dd if=/dev/zero bs=64k count=3000'`，接到任何能按秒统计字节数的东西上。板子要给发出去的数据加密，所以这个速率只能当下限看。

**数卡顿，不要看平均值。** `iperf3 -J -i 1` 会给出每一秒的速率。我们数的是低于中位数四分之一的秒数，以及它们连续出现的长度。一条 3 s 完美、7 s 不通的链路，平均值是看不出来的。

**卡顿的时候看板子。** 每秒一次，读 `/sys/class/net/wlan0/statistics` 里这个接口的计数，以及 `/proc/interrupts` 里 SDIO 控制器的中断数。在这里，卡顿期间它们全都不动：没有发出，没有收到，没有中断；而数据在流动时每秒有 2 到 6 万次中断。

我们自己的脚本骗了我们三次：

- `ssh board "echo $(some command)"` 会在你敲命令的那台机器上执行那条命令。用单引号。
- 为了让 ssh 脱离终端而用的 `setsid ssh ...`，在 ssh 打印出任何东西之前就返回了。`setsid -w` 会等它。
- 命令行里本身含有某个模式时，`pkill -f 模式` 会把正在执行它的那个 shell 杀掉。

## 陷阱

- **手机一直连着，说明不了信标的任何问题。** 我们的手机靠主动去问，撑了好几分钟。
- **不是原因，每一样都试过、没有效果：** 换信道；驱动的 `rtw_btcoex_enable=0`；`rtw_power_mgnt=0 rtw_ips_mode=0`；`rtw_ant_num`；CPU 的调速器；因为卡上有个零件摸着很烫而对着板子吹的风扇；2 到 3 m 外 1 信道上一台 -26 dBm 的路由器。
- **选项变了，buildroot 不会重编 wpa_supplicant。** 旧的程序会说 `AP mode support not included in the build`。在 buildroot 目录里执行 `make wpa_supplicant-dirclean`，再编。
- **固件的名字。** 文件叫 `rtl8723bu_nic.bin`，驱动要的是 `rtl8723bs_nic.bin`。两者之间的链接由 buildroot 装上；用别的办法拼出来的根文件系统，要自己加。
- **`wlan0` 上有两个 DHCP 客户端。** 如果镜像里跑着 dhcpcd，它也会来管这个接口。在 `dhcpcd.conf` 里加 `denyinterfaces wlan0`。
- **驱动报出来的信息很少。** 板子上的 `iw dev wlan0 info` 不显示信道，`station dump` 只有信号强度。要从客户端那边量。

在分支上，给 dhcpcd 的那一行是在拼装根文件系统时加上的，由板子的 post-build 脚本追加，排在原来给 USB 接口的那一行后面：

在 SDK fork 的 `hardware-test` 分支上，`project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`：

```sh
# usb0 has a fixed address (ms-net); dhcpcd would add a link-local one.
grep -qx 'denyinterfaces usb0' "$R/etc/dhcpcd.conf" || echo 'denyinterfaces usb0' >> "$R/etc/dhcpcd.conf"

# hardware-test branch only: wlan0 belongs to S41wifi.
grep -qx 'denyinterfaces wlan0' "$R/etc/dhcpcd.conf" || echo 'denyinterfaces wlan0' >> "$R/etc/dhcpcd.conf"
```

## 检查

- 被动扫描几乎每次都能听到板子。
- Linux 客户端连上一分钟后，`beacon loss: 0`。
- 两个方向的 TCP 各跑 2 分钟不掉线。
- 发送量超过链路承载能力的 UDP 不会把连接弄断。

以上都在带修复的情况下做过。没做的：几个小时的长时间运行；同时连多个客户端；超出一张桌子的距离；不改配置而改驱动；另一块更早在没有修复时测过热点的板子。没有查的：为什么 UDP 有 45 Mbit/s 而发给这台手机的 TCP 只有 14；为什么板子上 `wlan0` 统计的接收丢弃数比接收包数还多；卡上那个零件为什么发烫。

## 每一块在哪里

现有的这点实现，在 [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) 的 [`hardware-test`](https://github.com/zhu30844/luckfox-pico-sdk/tree/hardware-test) 分支上，没有合并；其余在 SDK 自带的内核源码里。最后一列是每一块里属于这个产品自己的、拿去用时要改的东西。

| 哪一块 | 在哪里 | 这个产品自己的部分 |
|---|---|---|
| 编成模块的驱动，连同 `cfg80211` 和 `mac80211` | SDK，[`sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig) | 没有：厂商的配置里本来就有 |
| SDK 自己的 WiFi 开关，保持关闭 | `hardware-test` 分支，[板级配置](https://github.com/zhu30844/luckfox-pico-sdk/blob/hardware-test/project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk) | 只有那段注释 |
| 固件、带热点模式的 wpa_supplicant、`iw` 和 `iperf3` | `hardware-test` 分支，[`sysdrv/tools/board/buildroot/motionsense_defconfig`](https://github.com/zhu30844/luckfox-pico-sdk/blob/hardware-test/sysdrv/tools/board/buildroot/motionsense_defconfig)；在 `main` 上这个文件由 [`buildroot/buildroot-packages.fragment`](../../buildroot/buildroot-packages.fragment) 生成 | 留哪些工具：热点运行并不需要 `iw`、`iperf3`、`wpa_cli` 和 `wpa_passphrase` |
| 让固件有驱动要的那个名字 | buildroot 的 `linux-firmware` 包，链接是它建的。`hardware-test` 分支在 overlay 里又放了一份，[`lib/firmware/rtlwifi/rtl8723bs_nic.bin`](https://github.com/zhu30844/luckfox-pico-sdk/blob/hardware-test/project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense/lib/firmware/rtlwifi/rtl8723bs_nic.bin)，那一份是多余的 | 没有 |
| 加载模块、开热点或作客户端，以及 DHCP 服务 | `hardware-test` 分支，overlay 里的 [`etc/init.d/S41wifi`](https://github.com/zhu30844/luckfox-pico-sdk/blob/hardware-test/project/cfg/BoardConfig_MotionSense_Pro_Max/overlay/overlay-motionsense/etc/init.d/S41wifi) | 热点的地址和分配的地址范围、放那两个文件的目录，以及模块所在的位置。它加载四个模块，其实两个就够 |
| 不让 dhcpcd 管 `wlan0` | `hardware-test` 分支，[`project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh`](https://github.com/zhu30844/luckfox-pico-sdk/blob/hardware-test/project/cfg/BoardConfig_MotionSense_Pro_Max/motionsense-rootfs-post.sh) | 接口的名字 |
| 热点的配置，带 `wps_disabled=1` | 板子上的一个文件 `/userdata/wifi/ap.conf`；不在任何仓库里 | 名字、密码和信道 |
| 把信标压住的那个判断 | SDK，[`sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/staging/rtl8723bs/core/rtw_ap.c) 里的 `start_bss_network` | 没有：厂商的源码，没有改动 |

分支上总共大约 80 行，其中 67 行是那个启动脚本。
