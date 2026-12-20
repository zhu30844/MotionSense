# 软件需求

[English](software.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

板子上的镜像必须为使用它的人做到什么。这是第一次收集，2026-12-20 从其他文档已经写下的内容里整理出来：[README](../../README_cn.md)、[路线图](../roadmap/README_cn.md)、[`design/`](../design/README_cn.md) 里的方案和 [api_cn.md](../web/api_cn.md)。没有添加任何别处没写过的内容，也没有为它在板子上试过任何东西。仓库主人心里有、但没人写下来的需求，这里还没有；这份清单主人也还没有过一遍。

## 给谁用

想知道某个地方发生了什么的人，那个地方静止几个小时、动几秒钟：合用的冰箱、储物柜、地下室。他们烧好一块板子，插上卡，放在那里。之后从同一个网络里的电脑或手机，或者通过一根 USB 线，打开页面，很快看完一天。不指望他们配置任何东西，板子运行时也没人盯着。

## 表格怎么读

编号不会重用，需求被去掉之后也一样。新需求取它那一组的下一个编号。

| 状态 | 含义 |
|---|---|
| 已实现 | 文档说它在 `main` 上已经做出来了 |
| 2.0 要有 | [2.0 里程碑](../roadmap/milestones_cn.md#20-里程碑)里还没勾的一项 |
| 2.0 之后 | 列在 [2.0 之后](../roadmap/milestones_cn.md#20-之后) |
| 已商定 | 定了还没做，也没有里程碑 |
| 未定 | 想要，还没有定 |
| 重构中 | 属于网页界面，而网页界面正在为 2.0 重做。`main` 上的可能是旧的样子、新的样子，或者两个都有，在 2.0 发布之前都不保证能用 |

状态跟着 [milestones_cn.md](../roadmap/milestones_cn.md) 走：那边勾掉一项，这里对应的那一行在同一个 pull request 里改。

## 录像

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| REC-1 | 烧好的板子，插着卡和摄像头，上电就开始录，不用装任何东西，也不用配置 | 已实现 | [README](../../README_cn.md#使用) |
| REC-2 | 一天是一段连续的录像。两次活动之间的内容一点都不丢 | 已实现 | [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#问题) |
| REC-3 | 画面静止时按低帧率录，出厂是每秒 1 帧，回放时是加速的。有东西在动时按全帧率录，每秒约 30 帧，回放是实时的 | 已实现 | [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#时间轴模型) |
| REC-4 | 一个动作完整地按全帧率录下来：只有在合并间隔内没有任何东西动过，帧率才降回去，这个间隔不改的话是 5 秒。现在是第一帧静止就降回去 | 2.0 要有 | [events_cn.md](../design/events_cn.md#事件)、[issue 78](https://github.com/zhu30844/MotionSense/issues/78) |
| REC-5 | 日期和时间烧进画面，录像和实时画面都有 | 已实现 | [README](../../README_cn.md#功能) |
| REC-6 | 每一段活动存成一个事件：一个带类型的时间区间，什么时候开始、什么时候结束，以及它在录像里的位置。现在是大约每秒存一个标记，没有钟点 | 2.0 要有 | [events_cn.md](../design/events_cn.md#存什么) |
| REC-7 | 掉电最多丢掉正在写的那一个分段 | 已实现 | [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#分段与-gop) |
| REC-8 | 掉电时还没结束的事件，在下次启动时补上结束时间，取录像实际录到的位置 | 2.0 要有 | [events_cn.md](../design/events_cn.md#打断) |
| REC-9 | 存储满了录像也不停：剩余空间低于设定值时删掉最早的一天，出厂设定是 2 GB | 已实现 | [README](../../README_cn.md#要求) |
| REC-10 | 没有挂载存储时，不往任何地方写；存储出现后开始录 | 已实现 | [board-file_cn.md](../design/board-file_cn.md)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程) |
| REC-11 | 用户能改的东西，录像、检测、时间戳和清理，都在一个文件里。没有这个文件的板子按默认值录 | 已实现 | [configuration_cn.md](../design/configuration_cn.md) |
| REC-12 | 单是光线变化不会让录像切到全帧率 | 2.0 之后 | [milestones_cn.md](../roadmap/milestones_cn.md#功能) |
| REC-13 | 用 NPU 检测画面里的人 | 2.0 之后 | [milestones_cn.md](../roadmap/milestones_cn.md#功能) |

## 网页界面

浏览器从板子上得到什么，分两组：前端是页面，后端是 agent 提供给页面的东西。路由和字段遵守的规则在 [api_cn.md](../web/api_cn.md) 里。两组都在为 2.0 重做，所以这里每一行都标为重构中；还不存在的东西，在它那一行里写明。

### 前端

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| FE-1 | 有一个页面实时播放实时画面 | 重构中 | [milestones_cn.md](../roadmap/milestones_cn.md#前端) |
| FE-2 | 日历显示哪些天有录像，以及每天有多少活动 | 重构中 | [README](../../README_cn.md#截图) |
| FE-3 | 一天作为一段录像播放，每一段活动都标在进度条上 | 重构中 | [README](../../README_cn.md#用途) |
| FE-4 | 有一个页面显示板子的状态 | 重构中 | [README](../../README_cn.md#功能) |
| FE-5 | 页面是一个用 Vue 和 Vite 写的应用，手写页面有的功能它都有 | 重构中 | [milestones_cn.md](../roadmap/milestones_cn.md#前端) |
| FE-6 | 有一个页面显示日志，同时显示安全模式和坏启动的次数。现在还没有 | 重构中 | [milestones_cn.md](../roadmap/milestones_cn.md#前端) |
| FE-7 | 有一个页面可以发送升级包。现在还没有 | 重构中 | [milestones_cn.md](../roadmap/milestones_cn.md#升级) |
| FE-8 | 有一个页面让用户改设置。现在还没有，也还没有定 | 重构中 | [milestones_cn.md](../roadmap/milestones_cn.md#板子) |
| FE-9 | 在直播页面上可以操作云台。还没做：它需要底板上的两个舵机 | 重构中 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| FE-10 | 展示记录下来的温度和湿度，显示在回放的时间轴上。还没做 | 重构中 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板) |

### 后端

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| BE-1 | 实时画面最多同时提供给四个观看者 | 重构中 | [api_cn.md](../web/api_cn.md#接口) |
| BE-2 | 板子报告自己的状态：版本、运行时间、内存、处理器占用、温度，以及最后一个有录像的日子 | 重构中 | [api_cn.md](../web/api_cn.md#字段) |
| BE-3 | 板子说明哪些天有录像，以及某一天的分段和活动在哪里 | 重构中 | [api_cn.md](../web/api_cn.md#路径) |
| BE-4 | 页面、接口和录像是三类地址，互相不会撞 | 重构中 | [api_cn.md](../web/api_cn.md#三个命名空间) |
| BE-5 | 每个接口的字段都遵守 [api_cn.md](../web/api_cn.md#字段) 的规则。现在还有三处不遵守 | 重构中 | [milestones_cn.md](../roadmap/milestones_cn.md#前端) |
| BE-6 | 设置通过一个接口读取和替换。现在还没有 | 重构中 | [api_cn.md](../web/api_cn.md#接口) |
| BE-7 | 云台通过一个接口来转动，FE-9 调用的就是它。现在还没有：它需要底板上的两个舵机 | 重构中 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| BE-8 | 请求在到达路由之前先经过认证中间件。现在还没有。UPD-6 和 ACC-1 靠的就是它 | 重构中 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| BE-9 | 记录温度和湿度：由 agent 从底板的传感器读出，存在卡上，并提供给页面。还没做 | 重构中 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板) |

## 存储

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| STO-1 | 录像、配置和日志放在可移除的存储上，位置由镜像声明，所以 SD 卡和 U 盘对程序来说是一样的 | 已实现 | [board-file_cn.md](../design/board-file_cn.md) |
| STO-2 | 一张不带 `orphan_file` 特性的 ext4 卡就够了：板子不要求别的准备 | 已实现 | [sd-card_cn.md](../design/sd-card_cn.md) |
| STO-3 | 另一个版本的录像目录树整个放到一边。不转换，清理也永远不删它；状态页说明它占了多少空间，并提供格式化这张卡 | 2.0 要有 | [events_cn.md](../design/events_cn.md#版本) |
| STO-4 | 卡上只有录像，没有任何秘密。设置和秘密放在板子上。现在设置还在卡上 | 2.0 要有 | [events_cn.md](../design/events_cn.md#东西放在哪) |
| STO-5 | 在运行中的板子上长按一个按键，擦掉设置和秘密；忘了密码也是这样解决 | 2.0 要有 | [events_cn.md](../design/events_cn.md#东西放在哪) |
| STO-6 | 卡上的录像不用板子，在电脑上就能播放 | 已实现 | [events_cn.md](../design/events_cn.md#东西放在哪) |

## 无人值守

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| RUN-1 | 程序退出了就重新启动 | 已实现 | [supervision_cn.md](../design/supervision_cn.md) |
| RUN-2 | 录像进程不再存帧时，不管什么原因，大约 45 秒内复位板子 | 已实现 | [supervision_cn.md](../design/supervision_cn.md) |
| RUN-3 | 只有录像可以复位板子。页面卡死、某个部件失效、网络断了，都不会 | 已实现 | [supervision_cn.md](../design/supervision_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| RUN-4 | 录像进程一直失败的板子不再重试，并且保持能连上，好让人查看和升级 | 已实现 | [supervision_cn.md](../design/supervision_cn.md) |
| RUN-5 | 录像进程和网页界面各坏各的：任何一个都能停下或重启，不影响另一个 | 已实现 | [README](../../README_cn.md#整体结构) |
| RUN-6 | 板子上没有的部件，或者失效了的部件，不拖住其余部分，而且它的状态看得到 | 2.0 要有 | [modules_cn.md](../design/modules_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#底板) |
| RUN-7 | 按下底板上的安全停止按钮，安全地关闭录像进程 | 2.0 要有 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板) |

## 时间

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| TIME-1 | 时间按本地时区显示和记录，包括夏令时，时区由镜像带着 | 已实现 | [timezone_cn.md](../design/timezone_cn.md) |
| TIME-2 | 可以从电脑上设置时间 | 已实现 | [timezone_cn.md](../design/timezone_cn.md) |
| TIME-3 | 板子没有网络也能保持时间。有两个时钟时相信更好的那个；没有可信时钟的板子，启动时的日期不早于镜像带着的那个日期 | 2.0 要有 | [clocks_cn.md](../design/clocks_cn.md)、[issue 109](https://github.com/zhu30844/MotionSense/issues/109) |
| TIME-4 | 没有电脑也没有网络的人也能设置时间，比如由打开页面的浏览器来设 | 未定 | [clocks_cn.md](../design/clocks_cn.md#第一次对时) |

## 网络

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| NET-1 | 在以太网上，板子从网络里的 DHCP 服务器拿地址 | 已实现 | [README](../../README_cn.md#使用) |
| NET-2 | 用 USB 线连到电脑或手机时，板子是一块地址固定的网卡，并给对端分配地址。对端自己上网的路不受影响。在 Linux 上试过，Android 上手动试过；macOS 和 Windows 没试过 | 已实现 | [usb-network_cn.md](../design/usb-network_cn.md) |
| NET-3 | 板子的硬件地址，以太网的和 USB 的，每次启动都一样，重新烧镜像之后也一样 | 已实现 | [ethernet-address_cn.md](../design/ethernet-address_cn.md)、[usb-network_cn.md](../design/usb-network_cn.md) |
| NET-4 | 以太网上没有 DHCP 服务器应答时，板子取一个固定地址，这样直接用网线连它、手动设了地址的电脑能连上 | 已商定 | [modules_cn.md](../design/modules_cn.md#网口的备用地址) |
| NET-5 | 通过 Wi-Fi 连上板子，作为客户端或者热点。临时方案是一个按键，按下后开一个热点，通过它只能连到摄像头 | 2.0 之后 | [milestones_cn.md](../roadmap/milestones_cn.md#网络按钮临时方案) |
| NET-6 | 板子的主机名以芯片序列号的四个字符结尾，好让外壳上的标签对得上 | 未定 | [decisions_cn.md](../roadmap/decisions_cn.md#还没定的) |

## 升级

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| UPD-1 | 运行中的板子，通过 HTTP 发给它一个包就能升级 | 已实现 | [updates_cn.md](../design/updates_cn.md) |
| UPD-2 | 升级过程中任何时候掉电，板子都还能启动，并把升级做完 | 已实现 | [updates_cn.md](../design/updates_cn.md) |
| UPD-3 | 给别的板子的包、损坏的包、带着不许写的部分的包，在擦除任何东西之前就被拒绝 | 已实现 | [updates_cn.md](../design/updates_cn.md) |
| UPD-4 | 板子说明自己运行的是哪个版本，这样能看出升级有没有成功 | 已实现 | [milestones_cn.md](../roadmap/milestones_cn.md#升级) |
| UPD-5 | 升级需要的分区表在 2.0 发布之前就位，以后的版本不会为了它要求重新烧录 | 已实现 | [partitions_cn.md](../design/partitions_cn.md) |
| UPD-6 | 不登录就不能升级板子 | 2.0 要有 | [milestones_cn.md](../roadmap/milestones_cn.md#升级) |

## 谁能进来

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| ACC-1 | 登录把网络上的人挡在外面。它不打算挡住能碰到板子的人 | 2.0 之后 | [events_cn.md](../design/events_cn.md#东西放在哪)、[milestones_cn.md](../roadmap/milestones_cn.md#功能) |

在那之前，任何能连到板子的人都能看，也能刷它。[README](../../README_cn.md#适用范围) 写明了这一点，并且说只在自己掌控的网络里用。

## 运行在什么上

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| PLAT-1 | Luckfox Pico Pro Max：RV1106，256 MB SPI NAND | 已实现 | [README](../../README_cn.md#要求) |
| PLAT-2 | 同一个镜像在带底板的核心板上和不带底板的核心板上都能运行。底板上的东西现在一样都还没用上 | 已实现 | [clocks_cn.md](../design/clocks_cn.md#在用户空间里选) |
| PLAT-3 | 板子上有什么，由镜像里的一个文件声明。程序在每块板子上都一样 | 已实现 | [board-file_cn.md](../design/board-file_cn.md) |
| PLAT-4 | 底板上的所有东西都用上：云台的两个舵机、OLED、温湿度传感器、时钟、带硬件地址的芯片、第二个卡槽、安全停止按钮、指示灯和输入电压。网络按钮是 NET-5 | 2.0 要有 | [milestones_cn.md](../roadmap/milestones_cn.md#底板)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md) |
| PLAT-5 | Luckfox Pico Ultra，作为单独的一个产品，带音频 | 2.0 之后 | [milestones_cn.md](../roadmap/milestones_cn.md#luckfox-pico-ultra) |
| PLAT-7 | 四寸屏幕、麦克风和扬声器 | 2.0 之后 | [milestones_cn.md](../roadmap/milestones_cn.md#功能) |

## 开发它

| 编号 | 需求 | 状态 | 写在哪里 |
|---|---|---|---|
| DEV-1 | 没有板子也能做页面：真正的录像进程和真正的 agent 在电脑上运行，产生板子格式的数据 | 已实现 | [milestones_cn.md](../roadmap/milestones_cn.md#开发) |
| DEV-2 | 镜像在 x86-64 的 Linux 电脑上构建，用 SDK fork 带的容器 | 已实现 | [README](../../README_cn.md#构建) |

## 不要求

有意不做的。每一项都是定过的，要重新提需要新的理由。

| 什么 | 写在哪里 |
|---|---|
| 安防产品。这里的东西都没有做过安全审查 | [README](../../README_cn.md#适用范围) |
| RTSP，以及任何需要它的东西 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| 在 USB 网络上按名字找到板子，以及那里的旧版 Windows | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| 由用户关掉某个模块 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| 保留 1.x 的录像或配置：2.0 从重新烧录和一张空卡开始 | [milestones_cn.md](../roadmap/milestones_cn.md#20-里程碑) |
| 升级之后退回原来的版本 | [updates_cn.md](../design/updates_cn.md) |
| 事件列表，以及缩略图 | [events_cn.md](../design/events_cn.md#不在这份设计里) |
| 加密的卡 | [events_cn.md](../design/events_cn.md#东西放在哪) |
| 为了恢复网络而复位板子 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
| Pro Max 上的音频 | [decisions_cn.md](../roadmap/decisions_cn.md#已经定的) |
