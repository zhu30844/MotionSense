# 总览

[English](overview.md) | 简体中文

[docs](../README_cn.md) / [architecture](README_cn.md)

最后编辑：2026-12-20

运行中的板子有哪些部分，它们怎么连在一起。这一篇是 2026-12-20 根据 [`design/`](../design/README_cn.md) 里的方案和 `main` 上的源码树整理的；没有为它在板子上试过任何东西。每个部分只写到其他部分需要知道的程度，其余的在它旁边标出的那篇方案里。

## 板子周围

| 什么 | 怎么和板子打交道 |
|---|---|
| 摄像头 | 通过 SoC 的 ISP。只有录像进程读它 |
| 存储 | 一张 SD 卡，挂载在[板级文件](../design/board-file_cn.md)说的位置。上面是录像、配置和日志 |
| 浏览器 | 页面和数据走 HTTP，实时画面走 WebRTC，通过以太网或 USB 网络 |
| 带 adb 的电脑 | 通过 USB。调试板子靠它，`./ms` 也是通过它连到板子 |
| 升级包 | 通过 HTTP 发来，写入之前放在闪存里 |
| 底板 | 2.0 跑在它上面：带两个舵机的云台、OLED、传感器、时钟等等。同一个镜像带不带它都能运行。它上面的部件 agent 现在一样都还没有驱动 |

## 各个部分

```
   camera                                   browser
     |                                         |
     v                                  HTTP and WebRTC
+--------------------+   live H264   +--------------------+
|    MotionSense     | ------------> | motionsense-agent  |
|  the recorder, C   |  unix socket  |  the agent, Go     |
+--------------------+               +--------------------+
     | writes                 reads |          | stores
     v                              v          v
+-----------------------------------------+  +-------------------+
| storage: DCIM/ and MotionSense/         |  | /userdata/update/ |
+-----------------------------------------+  +-------------------+
                                                       |
     started and watched by S99motionsense         ms-update,
                                                  then recovery
```

| 部分 | 在源码里 | 管什么 | 方案 |
|---|---|---|---|
| 录像进程，`MotionSense` | `src/`、`include/` | 摄像头、检测、编码、画面里的时间戳、存储上的分段和数据库、清理、看门狗 | [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md)、[events_cn.md](../design/events_cn.md) |
| agent，`motionsense-agent` | `agent/` | 网络这一侧：页面、接口、送到浏览器的实时画面、接收升级包 | [api_cn.md](../web/api_cn.md) |
| 页面 | `agent/static/`，手写的；`agent/web/`，用 Vue 写的，放在 `/v2/` 下 | 用户看到的东西。它们是 agent 二进制里面的文件 | [api_cn.md](../web/api_cn.md#页面) |
| 启动脚本 | `onboard/` | 把板子带起来：`RkLunch.sh` 里是摄像头的内核模块和以太网地址，`S50usbdevice` 里是 USB 网络，`S99motionsense` 里是两个程序 | [device-layout_cn.md](../design/device-layout_cn.md)、[supervision_cn.md](../design/supervision_cn.md) |
| 升级程序 | `onboard/update/` | 检查一个包并把它写进去：运行中的系统里是 `ms-update`，recovery 系统里是 `recovery.sh` | [updates_cn.md](../design/updates_cn.md) |
| 镜像 | SDK fork 里的板级配置 | 分区表、内核和它的设备树、根文件系统以及从里面去掉的东西 | [partitions_cn.md](../design/partitions_cn.md)、[board-configuration_cn.md](../build/board-configuration_cn.md) |
| 电脑上 | `ms`、`scripts/`、`vendor/pcsim` | 日常命令、打包，以及不用板子就能运行录像进程和 agent 的模拟器 | [手册](../manual/README_cn.md) |

## 它们之间传递什么

| 谁和谁 | 什么 | 规矩 |
|---|---|---|
| 录像进程和 agent | 实时画面，H264 帧，走 unix 套接字 `/tmp/motionsense-stream.sock`。录像进程创建它，agent 去连 | 录像不经过它。套接字坏了，丢的是实时画面，别的不受影响 |
| 录像进程和 agent | 存储上的录像和它们的数据库 | 录像进程是唯一的写入者。agent 打开它们只是为了读 |
| 录像进程和用户 | 存储上的 `config.json` | 由录像进程按默认值写一次，启动时读一次，之后永远不覆盖 |
| 镜像和两个程序 | `/etc/motionsense/board.json` | 只读。它说板子上有什么；`config.json` 说用户要什么 |
| agent 和升级程序 | `/userdata/update/` 里的包，以及之后那里的结果和日志 | agent 存下包并运行 `ms-update`。它什么都不删 |
| 升级程序和引导加载程序 | `misc` 里的一个标记 | `ms-update` 最后才设它，recovery 最后才清它，所以掉电后刷写从头再来 |
| 启动脚本和录像进程 | 退出状态，以及 `/userdata/motionsense/` 里的坏启动计数 | 连续五次很快退出就重启板子；坏启动太多就只启动 agent |
| 录像进程和 SoC | `/dev/watchdog` | 只在有帧存下去的时候才喂 |
| agent 和浏览器 | [api_cn.md](../web/api_cn.md) 里的路由 | 三个命名空间：`/api/`、`/media/`，以及页面 |

## 录像进程里面

摄像头的画面从 ISP 出来走三条路，每条路有自己的线程。

| 线程 | 做什么 |
|---|---|
| record | 取全尺寸的帧，留下当前帧率要的那些，改写它们的时间，送去编码，再把结果排给 writer |
| writer | 唯一碰存储的线程：把编码后的码流切成分段，写播放列表和数据库，新的一天开一个新目录，空间不够时删掉最早的一天 |
| detection | 在画面的一份小尺寸副本上读运动检测的结果，设置 record 线程跟随的状态 |
| live | 取第二个编码器的帧，推进套接字 |
| timestamp | 重画烧进两路画面的日期和时间 |

主线程喂看门狗，而且只在已存帧数增加的时候才喂。

## agent 里面

| `agent/internal/` 下的包 | 做什么 |
|---|---|
| `server` | 路由：状态、录像、媒体文件、升级 |
| `stream` | 从套接字读帧，通过 WebRTC 发给浏览器，共用一条轨道 |
| `recording` | 知道录像在存储上的布局，拒绝会跑出这个布局的路径 |
| `database` | 读录像进程的数据库 |
| `board` | 读板级文件 |
| `peripheral` | OLED 和舵机的代码。别的包现在都还没用到它 |

## 跨部分成立的规矩

- **只有一个写入者。** 只有录像进程写录像和它们的数据库。其余的都只读。
- **agent 从不删除文件**，也从不截断不是它自己写的文件。要去掉的东西由板子上的脚本或录像进程去删。
- **agent 从不碰厂商的媒体栈**，构建时不带 cgo：一个静态二进制。
- **两个程序各坏各的。** 任何一个都能退出再启动，另一个除了实时画面之外察觉不到。
- **看门狗属于录像。** 别的东西都不复位板子：页面卡死不会，部件失效不会，网络断了也不会。
- **板子上有什么和用户要什么是两个文件。** 前一个是镜像的，只读；后一个是用户的。
- **程序在每块板子上都一样。** 板子之间的差别在镜像里。
- **厂商的文件保持原样**，除非某个开关没法在我们自己的文件里声明。不得不改的那些列在 [upstream-deltas_cn.md](../build/upstream-deltas_cn.md) 里。
- **卡既不保密，也不可信。** 在 [events_cn.md](../design/events_cn.md#东西放在哪) 里商定了，现在还不成立：设置还在卡上。

## 哪个部分回应哪条需求

编号是 [software_cn.md](../requirements/software_cn.md) 里的。

| 需求 | 由谁回应 |
|---|---|
| REC-1 | 镜像和启动脚本：两个程序都在镜像里，开机就启动 |
| REC-2 到 REC-8 | 录像进程：record、detection 和 writer 线程 |
| REC-9、REC-10 | 录像进程的 writer，存储在哪里由板级文件说 |
| REC-11 | 录像进程，读 `config.json` |
| FE-1 到 FE-8 | 页面：`agent/static/`，以及取代它的 `agent/web/` |
| FE-9、BE-7 | 直播页面、agent 里的一个接口，以及 `peripheral` 下的舵机代码。还没做 |
| BE-1 | 录像进程的 live 线程、套接字，以及 agent 里的 `stream` |
| BE-2 到 BE-6 | agent 里的 `server` 和 `database` |
| BE-8 | agent 里的 `server`，在它的路由前面。还没做 |
| FE-10、BE-9 | 页面、`server`，以及 agent 里管传感器的模块。还没做 |
| STO-1、STO-2 | 板级文件，以及内核设备树里卡槽的部分 |
| STO-3 到 STO-5 | 目录树归录像进程，设置归 agent，复位归 recovery。还没做 |
| STO-6 | writer 留在卡上的布局 |
| RUN-1 到 RUN-4 | `S99motionsense` 和录像进程的看门狗 |
| RUN-5 | 分成两个程序，套接字是它们之间唯一的实时连接 |
| RUN-6 | agent 里的模块。还没做 |
| RUN-7 | 底板上的一个按钮、启动脚本和录像进程。还没做 |
| TIME-1、TIME-2 | 镜像里的时区文件，两个程序都读它；`./ms time` |
| TIME-3 | 启动早期的一个脚本，以及内核的配置。还没做 |
| NET-1 到 NET-4 | 启动脚本和系统自带的程序。agent 不修任何接口 |
| UPD-1 到 UPD-5 | agent 的升级路由、升级程序，以及分区表 |
| UPD-6、ACC-1 | agent 和页面。还没做 |
| PLAT-1 到 PLAT-3 | 镜像和板级文件 |
| DEV-1 | `vendor/pcsim` 和 `scripts/pcsim.sh` |

## 要变的地方

| 什么 | 什么时候 | 方案 |
|---|---|---|
| 数据库把事件存成时间区间，帧率和事件变成同一个决定 | 2.0 | [events_cn.md](../design/events_cn.md) |
| 设置和秘密从卡上搬到 `/userdata`，agent 成为它们的写入者 | 2.0 | [events_cn.md](../design/events_cn.md#东西放在哪) |
| Vue 页面取代手写页面，离开 `/v2/` | 2.0 | [milestones_cn.md](../roadmap/milestones_cn.md#前端) |
| agent 驱动底板上的部件，并为板子可能没有的每个部件保持一个状态 | 2.0 | [modules_cn.md](../design/modules_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#底板) |
| 启动时由一个脚本选时钟 | 2.0 | [clocks_cn.md](../design/clocks_cn.md) |
