# MotionSense 方案

[English](README.md) | 简体中文

[docs](../README_cn.md)

最后编辑：2026-12-20

MotionSense 里那些专门为它设计、而不是从别处拿来的部分，记在这里：问题是什么，选了什么、为什么，以及这份方案到哪里为止。有的已经实现，有的商定了还没做；每篇都会写明。一篇讲一个部分。各部分怎么拼在一起，见 [`architecture/`](../architecture/README_cn.md)；它们是为了什么，见 [`requirements/`](../requirements/README_cn.md)。

## 索引

| 文档 | 讲什么 |
|---|---|
| [设备端布局](device-layout_cn.md) | 运行中的板子上每样东西在哪里，以及它是怎么启动的 |
| [板级文件](board-file_cn.md) | 镜像里那份声明板子上有什么的文件 |
| [配置](configuration_cn.md) | `config.json`：用户可以改什么，逐个键说明 |
| [分区](partitions_cn.md) | 分区表，以及每个分区是干什么的 |
| [升级](updates_cn.md) | 运行中的板子怎么通过 recovery 系统升级 |
| [agent 里的模块](modules_cn.md) | 板子上可能没有的每个部件各有一个状态，两类故障，以及网口的备用地址：讨论过，还没有实现 |
| [进程监管](supervision_cn.md) | 录像停下来时的三层防线，从重启进程到看门狗 |
| [以太网地址](ethernet-address_cn.md) | 地址存在哪里，是怎么选出来的 |
| [USB 网络的地址](usb-network_cn.md) | USB 网络的两个地址，以及为什么要把它们固定下来 |
| [SD 卡](sd-card_cn.md) | 卡上的文件系统必须有什么、不能有什么 |
| [时钟](clocks_cn.md) | 板子有两个、一个或没有可信的时钟时，由哪个来设置时间：已经商定，还没有实现 |
| [时区](timezone_cn.md) | 没有时区数据库时本地时间怎么来 |
| [事件与录像数据库](events_cn.md) | 把事件记成时间区间：已经商定，还没有实现 |
| [自适应延时摄影 PTS](adaptive-timelapse-pts_cn.md) | 同一条码流，画面静止时是延时摄影，有动静时是实时 |
