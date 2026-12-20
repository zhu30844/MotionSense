# 网络

[English](network.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`NET` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## NET-1：以太网上用 DHCP 拿地址

**定义。** 在以太网上，板子从网络里的 DHCP 服务器拿地址。

**详细描述。** 暂无。

**笔记。** 写在 [README](../../README_cn.md#使用)、[modules_cn.md](../design/modules_cn.md#网口的备用地址)。板子在以太网上不分配地址。

## NET-2：USB 线上是一块网卡

**定义。** 用 USB 线连到电脑或手机时，板子是一块地址固定的网卡，并给对端分配地址。

**详细描述。** 板子在 `172.32.0.93`。对端从十个地址里拿到一个，租约里没有路由器也没有 DNS 服务器，所以对端自己上网的路不受影响。网卡是 NCM，Linux、macOS、Windows 11 和 Android 都认。线拔了再插回去，大约两秒后板子重新出现在总线上。

**笔记。** 写在 [usb-network_cn.md](../design/usb-network_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)。在 Linux 上试过，Android 上手动试过。macOS 和 Windows 没试过。

## NET-3：硬件地址不变

**定义。** 板子的硬件地址，以太网的和 USB 的，每次启动都一样，重新烧镜像之后也一样。

**详细描述。** 每个地址都从芯片的序列号算出来。以太网地址放在 vendor storage 里，升级和重新烧录都不写它。工厂写在那里的地址，以及标记为手动选定的地址，不去动。

**笔记。** 写在 [ethernet-address_cn.md](../design/ethernet-address_cn.md)、[usb-network_cn.md](../design/usb-network_cn.md)。从底板上的芯片取地址属于 PLAT-4。

## NET-4：没人应答时用固定地址

**定义。** 以太网上没有 DHCP 服务器应答时，板子取一个固定地址，这样直接用网线连它、手动设了地址的电脑能连上。

**详细描述。** 地址是 `10.93.0.1`，掩码 `255.255.255.0`。板子在以太网上仍然不分配地址。每块板子都是同一个地址，所以两块接在同一个没有 DHCP 服务器的交换机上会冲突；这个地址要写进手册，印在标签上。

**笔记。** 写在 [modules_cn.md](../design/modules_cn.md#网口的备用地址)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)。还没做，也没试过。

## NET-5：Wi-Fi

**定义。** 通过 Wi-Fi 连上板子，作为客户端或者热点。

**详细描述。** 临时方案：按下网络按钮，开一个十分钟的热点，通过它只能连到摄像头。密码是每台设备各自的默认值，印在标签上；OLED 显示一个能加入这个热点的二维码。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#网络按钮临时方案)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)。这些都还没做，也可能会变。它要等 Wi-Fi 卡。网络按钮暂时留在 2.0 之后。

## NET-6：带序列号的主机名

**定义。** 板子的主机名以芯片序列号的四个字符结尾，好让外壳上的标签对得上。

**详细描述。** 暂无。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#还没定的)。还没做。
