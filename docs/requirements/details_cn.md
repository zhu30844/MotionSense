# 需求详情

[English](details.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

每一条需求的全文，按组排。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。笔记先列出这条需求的出处，再写哪些还没做、没试过或没定。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## 给谁用

想知道某个地方发生了什么的人，那个地方静止几个小时、动几秒钟：合用的冰箱、储物柜、地下室。他们烧好一块板子，插上卡，放在那里。之后从同一个网络里的电脑或手机，或者通过一根 USB 线，打开页面，很快看完一天。不指望他们配置任何东西，板子运行时也没人盯着。

## 录像

### REC-1：上电就录

**定义**

烧好的板子，插着卡和摄像头，上电就开始录，不用装任何东西，也不用配置。

**详细描述**

两个程序都在镜像里，开机就启动。它们各自等存储出现，等多久都行。之后录像进程建好自己的目录，没有配置文件就按默认值写一份。

**笔记**

- 出处：[README](../../README_cn.md#使用)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程)

### REC-2：一天是一段录像

**定义**

一天是一段连续的录像：两次活动之间的内容一点都不丢。

**详细描述**

有东西动才开始录一段的做法，会丢掉两段之间发生的事，丢掉每一段的开头，还留下很多短文件。这里一整天是一条码流，新的一天开一个新的播放列表。

**笔记**

- 出处：[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#问题)

### REC-3：静止时低帧率，运动时全帧率

**定义**

画面静止时按低帧率录，回放时是加速的；有东西在动时按全帧率录，回放是实时的。

**详细描述**

出厂时低帧率是每秒 1 帧，全帧率是 30 帧，所以静止的一段回放起来比实际快 30 倍。两个值都在配置里，是 `ivs.fps_low` 和 `ivs.fps_high`。静止的一小时占的存储大约是运动一小时的三十分之一：按出厂码率，名义上是 60 MB 对 1.8 GB，这是编码器的目标值，不是量出来的文件大小。

**笔记**

- 出处：[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#时间轴模型)、[README](../../README_cn.md#用途)
- 一个动作的开头会丢，最多约一秒：检测需要时间，而更早的帧没有留着。见 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#局限)。

### REC-4：一个动作完整录下来

**定义**

一个动作完整地按全帧率录下来：只有在合并间隔内没有任何东西动过，帧率才降回去。

**详细描述**

合并间隔是 5 秒，可以改。有运动，事件开始，帧率升到全帧率；间隔内又有运动，两者都继续；整个间隔里没有运动，两者都结束。所以每个事件的结尾都有几秒按全帧率录的静止画面，能看到后来怎样了；一个人站着不动一小时不算一个事件。事件在哪里结束和帧率什么时候变，是同一个决定。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#事件)、[issue 78](https://github.com/zhu30844/MotionSense/issues/78)
- 现在是第一帧静止就降回去，所以一个动作被录成几截。合并间隔取代 `ivs.motion_debounce_ms`。

### REC-5：画面里的时间

**定义**

日期和时间烧进画面，录像和实时画面都有。

**详细描述**

它是本地时间。字号、边距和放在哪个角都在配置里，是 `osd.font_size`、`osd.margin` 和 `osd.position`。它是录像里每一帧唯一带着的钟点。

**笔记**

- 出处：[README](../../README_cn.md#功能)、[configuration_cn.md](../design/configuration_cn.md)、[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#局限)

### REC-6：活动存成事件

**定义**

每一段活动存成一个事件：一个带类型的时间区间，什么时候开始、什么时候结束，以及它在录像里的位置。

**详细描述**

目前唯一的类型是运动。时间是 UTC，以毫秒计。每个事件带着自己在录像里的位置，因为静止的部分被压缩了，进度条上的位置不是钟点的线性函数。事件留了一段自己的文本，给以后的类型写它要说的东西。帧号和各种计数不存。午夜会结束一个事件，运动还在继续的话就开始一个新的。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#存什么)、[events_cn.md](../design/events_cn.md#打断)
- 现在是有运动时大约每秒存一个标记，没有开始，没有结束，也没有钟点。

### REC-7：掉电只丢一个分段

**定义**

掉电最多丢掉正在写的那一个分段。

**详细描述**

一个分段是一个图像组，出厂是 60 帧：有东西在动时是 2 秒，画面静止时最多是实际一天里的一分钟。还没切出来的分段放在内存里。

**笔记**

- 出处：[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#分段与-gop)

### REC-8：掉电时没结束的事件补上结尾

**定义**

掉电时还没结束的事件，在下次启动时补上结束时间。

**详细描述**

事件在开始时写入，没有结束时间，结束时再把它补上。掉电之后，录像进程用录像实际录到的位置补上缺的结束时间，这个位置由播放列表给出。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#打断)

### REC-9：卡满了也继续录

**定义**

存储满了录像也不停：剩余空间低于设定值时删掉最早的一天。

**详细描述**

这个值是 `storage.disk_free_min_mb`，出厂是 2 GB。每隔 `storage.cleanup_every_ts` 个分段看一次剩余空间，出厂是 20。删录像按整天删。

**笔记**

- 出处：[README](../../README_cn.md#要求)、[configuration_cn.md](../design/configuration_cn.md)

### REC-10：没有存储就什么都不写

**定义**

没有挂载存储时，不往任何地方写；存储出现后开始录。

**详细描述**

板级文件说明存储在哪里，以及它可能不在。卡不在时，录像绝不能写进闪存。录像进程等多久都行，等的时候看门狗没有上膛。

**笔记**

- 出处：[board-file_cn.md](../design/board-file_cn.md)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程)、[supervision_cn.md](../design/supervision_cn.md)

### REC-11：设置在一个文件里

**定义**

用户能改的东西，录像、检测、时间戳和清理，都在一个文件里；没有这个文件的板子按默认值录。

**详细描述**

这个文件是 `config.json`。没有时录像进程按默认值写一份，启动时读一次。缺的键取默认值。类型不对的值被忽略，日志里有一条警告。不是合法 JSON 的文件原样留着，用默认值。

**笔记**

- 出处：[configuration_cn.md](../design/configuration_cn.md)
- 这个文件放在哪里要变：见 STO-4。

### REC-12：光线变化不触发

**定义**

单是光线变化不会让录像切到全帧率。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#功能)
- 里程碑里写的是环境光照补偿或替代方案。

### REC-13：检测到人

**定义**

用 NPU 检测画面里的人。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#功能)、[events_cn.md](../design/events_cn.md#事件)
- 人被预留为事件的又一种类型。

## 前端

前端就是页面。它正在为 2.0 重做，所以这里每条需求都标为重构中。

### FE-1：直播页面

**定义**

有一个页面实时播放实时画面。

**详细描述**

画面是走 WebRTC 的 H264，在 `<video>` 元素里播放。手写页面上有，`/v2/` 下的 Vue 页面上也有。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#前端)、[api_cn.md](../web/api_cn.md#接口)

### FE-2：日历

**定义**

日历显示哪些天有录像，以及每天有多少活动。

**详细描述**

一天的颜色表示它有多少活动：这一天的事件数，或者事件覆盖的时间。显示哪一个由页面决定。

**笔记**

- 出处：[README](../../README_cn.md#截图)、[events_cn.md](../design/events_cn.md#汇总)

### FE-3：回放一天

**定义**

一天作为一段录像播放，每一段活动都标在进度条上。

**详细描述**

页面显示的内容写在它的地址里，所以某一天可以收藏：`/#/playback/2026-11-22`。

**笔记**

- 出处：[README](../../README_cn.md#用途)、[api_cn.md](../web/api_cn.md#页面)
- 按现在录像的做法，没法跳到某个钟点。见 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#局限)。

### FE-4：状态页

**定义**

有一个页面显示板子的状态。

**详细描述**

显示的值就是 BE-2 的那些。格式由页面来排：接口发的是原始值。

**笔记**

- 出处：[README](../../README_cn.md#功能)、[api_cn.md](../web/api_cn.md#字段)

### FE-5：一个 Vue 应用

**定义**

页面是一个用 Vue 和 Vite 写的应用，手写页面有的功能它都有。

**详细描述**

它的路由是 hash 路由，因为 agent 只提供文件，没有回退到 `index.html` 的处理。在取代手写页面之前，Vue 页面放在 `/v2/` 下。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#前端)、[api_cn.md](../web/api_cn.md#页面)

### FE-6：日志页

**定义**

有一个页面显示日志，同时显示安全模式和坏启动的次数。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#前端)、[supervision_cn.md](../design/supervision_cn.md)
- 现在还没有。安全模式和坏启动次数就是 RUN-4 里的那两样。

### FE-7：升级页

**定义**

有一个页面可以发送升级包。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#升级)、[updates_cn.md](../design/updates_cn.md)
- 现在还没有。它要调用的接口已经有了：见 UPD-1。现在升级的结果是通过 adb 看的。

### FE-8：设置页

**定义**

有一个页面让用户改设置。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#板子)、[api_cn.md](../web/api_cn.md#接口)
- 现在还没有，也还没有定：文档里只把它当作以后会有的东西提到。它要调用 BE-6。

### FE-9：在直播页面上操作云台

**定义**

在直播页面上可以操作云台。

**详细描述**

云台托着摄像头，有两个舵机：一个管水平转，一个管俯仰。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)
- 还没做。它调用 BE-7。

### FE-10：时间轴上的温湿度

**定义**

记录下来的温度和湿度显示在回放的时间轴上。

**详细描述**

暂无。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)
- 还没做。读数来自 BE-9。

## 后端

后端是 agent 提供给页面的东西。它正在为 2.0 重做，所以这里每条需求都标为重构中。

### BE-1：实时画面，给四个观看者

**定义**

实时画面最多同时提供给四个观看者。

**详细描述**

观看者只需一次交换就开始：浏览器的 offer 发到 `POST /api/stream`，回来的 answer 里已经带着板子能被连到的每个地址。之后画面从 agent 走 UDP 到浏览器，不经过 HTTP 服务器。第五个观看者得到 503。不管录像当时是什么帧率，实时画面永远是实时的。

**笔记**

- 出处：[api_cn.md](../web/api_cn.md#接口)、[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#时间轴模型)

### BE-2：板子的状态

**定义**

板子报告自己的状态：版本、运行时间、内存、处理器占用、温度，以及最后一个有录像的日子。

**详细描述**

接口是 `GET /api/status`。板子说不出来的值是 `null`。不给负载均值：一块什么都没干的板子上它也在 10 左右。

**笔记**

- 出处：[api_cn.md](../web/api_cn.md#字段)、[api_cn.md](../web/api_cn.md#不显示的)
- 除了这些，还在发一套旧的、排好格式的字段，给手写页面用：见 BE-5。

### BE-3：哪些天有录像，一天里有什么

**定义**

板子说明哪些天有录像，以及某一天的分段和活动在哪里。

**详细描述**

接口是 `GET /api/recordings/calendar` 和 `GET /api/recordings/{date}`。录像本身是 `/media/` 下的文件。在 Pro Max 上用现在的数据库量过：日历 8 ms，带 3,400 个标记的一整天约 135 ms。

**笔记**

- 出处：[api_cn.md](../web/api_cn.md#路径)、[events_cn.md](../design/events_cn.md#汇总)

### BE-4：三类地址

**定义**

页面、接口和录像是三类地址，互相不会撞。

**详细描述**

`/api/` 下是接口，`/media/` 下是录像，其余的都是页面。

**笔记**

- 出处：[api_cn.md](../web/api_cn.md#三个命名空间)

### BE-5：字段的规则

**定义**

每个接口的字段都遵守同一套规则。

**详细描述**

名字用 camelCase。值是原始值，单位写在名字里。日期是 `YYYY-MM-DD`，时间是 RFC 3339。板子说不出来的值是 `null`。

**笔记**

- 出处：[api_cn.md](../web/api_cn.md#字段)、[milestones_cn.md](../roadmap/milestones_cn.md#前端)
- 现在还有三处不遵守：`/api/status` 里排好格式的字段，录像开始时间只给了钟点，日历里的 `state` 是个数字。

### BE-6：通过接口读写设置

**定义**

设置通过一个接口读取和替换。

**详细描述**

`GET /api/config` 读取，`PUT /api/config` 替换。

**笔记**

- 出处：[api_cn.md](../web/api_cn.md#接口)
- 现在还没有。有了它，agent 就成了设置的写入者，而设置要放到板子上：见 STO-4。

### BE-7：转动云台的接口

**定义**

云台通过一个接口来转动。

**详细描述**

舵机用 PWM 驱动，每次转完就停发脉冲，这样舵机静止时不抖。所属模块失效的舵机不给脉冲。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)、[modules_cn.md](../design/modules_cn.md#两类故障)
- 现在还没有。舵机的代码在 `agent/internal/peripheral` 里，还没有东西用它。FE-9 调用的就是这个接口。

### BE-8：认证中间件

**定义**

请求在到达路由之前先经过认证中间件。

**详细描述**

暂无。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)
- 现在还没有。它守哪些路由、用户怎么登录，还没有设计。UPD-6 和 ACC-1 靠的就是它。

### BE-9：记录温湿度

**定义**

记录温度和湿度，并提供给页面。

**详细描述**

agent 读底板上的传感器，一颗 SHT40，把读数存在卡上。没能读到的那一次在记录里就是缺的：不补任何值。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)、[modules_cn.md](../design/modules_cn.md#两类故障)
- 还没做。FE-10 显示这些读数。

## 存储

### STO-1：存储在镜像说的位置

**定义**

录像、配置和日志放在可移除的存储上，位置由镜像声明，所以 SD 卡和 U 盘对程序来说是一样的。

**详细描述**

位置是板级文件里的 `storage.root`，缺这个键时是 `/mnt/sdcard`。`DCIM/` 和 `MotionSense/` 建在它下面。

**笔记**

- 出处：[board-file_cn.md](../design/board-file_cn.md)

### STO-2：一张 ext4 卡就够

**定义**

一张不带 `orphan_file` 特性的 ext4 卡就够了：板子不要求别的准备。

**详细描述**

板子的 5.10 内核没法把带这个特性的文件系统挂成可写，而 e2fsprogs 1.47 及以后默认打开它；命令在 README 里。卡有时在第一次探测时不应答，所以设备树让内核可以重试。在一张 119 GiB 的卡上量过：顺序写 19 MB/s，远超录像需要的。

**笔记**

- 出处：[sd-card_cn.md](../design/sd-card_cn.md)、[README](../../README_cn.md#使用)

### STO-3：别的版本的目录树放到一边

**定义**

另一个版本的录像目录树整个放到一边：不转换，清理也永远不删它。

**详细描述**

目录树有一个版本号。录像进程发现版本不同时，把 `DCIM` 改名为 `DCIM-v<number>`，再开一个空的：只是一次改名，掉电不会让它停在一半。旧的录像仍然是普通的 HLS。状态页说明旧版本占了多少空间，并提供格式化这张卡；格式化由板子上的脚本做，agent 只是提出请求。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#版本)

### STO-4：卡上没有秘密

**定义**

卡上只有录像，没有任何秘密：设置和秘密放在板子上。

**详细描述**

卡既不保密，也不可信：拿到它的人能读上面的一切，上面的东西也可能被改过。秘密指密码的哈希、会话，以及以后的 Wi-Fi 凭据。它们放在 `/userdata` 里，设置也搬过去。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#东西放在哪)、[milestones_cn.md](../roadmap/milestones_cn.md#录制)
- 现在 `config.json` 还在卡上。

### STO-5：长按按键恢复出厂

**定义**

在运行中的板子上长按一个按键，擦掉设置和秘密。

**详细描述**

这件事由 recovery 来做，因为运行中的系统没法格式化自己挂着的东西。忘了密码也是这样解决。BOOT 按键可以用：系统运行时内核把它报告成一个按键。上电时按着它会让芯片进 Maskrom 模式，所以这个手势是在运行中的板子上长按。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#东西放在哪)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)
- 装在外壳里时，BOOT 按键要通过一个针孔才按得到。

### STO-6：卡在电脑上能播

**定义**

卡上的录像不用板子，在电脑上就能播放。

**详细描述**

录像是普通的 HLS，放在电脑读得了的文件系统上，没有加密。要加密，密钥就得放在板子上，所以它只挡得住拿走卡而留下板子的人。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#东西放在哪)

## 无人值守

### RUN-1：退出的程序重新启动

**定义**

程序退出了就重新启动。

**详细描述**

启动脚本给每个程序跑一个循环，程序退出两秒后把它重新启动。停止服务时先结束循环，所以升级过程中不会有东西又冒出来。

**笔记**

- 出处：[supervision_cn.md](../design/supervision_cn.md)

### RUN-2：录像卡住就复位

**定义**

录像进程不再存帧时，不管什么原因，大约 45 秒内复位板子。

**详细描述**

录像进程只在有帧存下去的时候才喂硬件看门狗，所以进程卡死、采集停住、卡被堵住，结果都一样。正常停止会解除它。

**笔记**

- 出处：[supervision_cn.md](../design/supervision_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#看过之后保持原样的)
- 录像进程收尾的时候看门狗仍然上着膛，所以退出途中崩溃的录像进程也会让板子复位。这一点看过之后保持原样：[issue 100](https://github.com/zhu30844/MotionSense/issues/100)。

### RUN-3：只有录像能复位板子

**定义**

只有录像可以复位板子：页面卡死、某个部件失效、网络断了，都不会。

**详细描述**

agent 从不碰看门狗。板子绝不为了恢复网络而复位，所有接口都断了也一样：录像还在继续，复位会丢掉一截。

**笔记**

- 出处：[supervision_cn.md](../design/supervision_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[modules_cn.md](../design/modules_cn.md#两类故障)

### RUN-4：一直失败的板子保持能连上

**定义**

录像进程一直失败的板子不再重试，并且保持能连上，好让人查看和升级。

**详细描述**

连续五次退出，每次都在启动后一分钟内，就重启板子。每次启动计一次数，录像进程运行满五分钟把计数清零。启动时发现计数超过五，就只启动 agent，不启动录像进程，这就是安全模式。下次重新上电再试。

**笔记**

- 出处：[supervision_cn.md](../design/supervision_cn.md)

### RUN-5：录像和网页各坏各的

**定义**

录像进程和网页界面各坏各的：任何一个都能停下或重启，不影响另一个。

**详细描述**

它们是两个程序，中间只有一个套接字，上面只走实时画面。录像不经过它。

**笔记**

- 出处：[README](../../README_cn.md#整体结构)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程)

### RUN-6：缺了部件不拖住其余部分

**定义**

板子上没有的部件，或者失效了的部件，不拖住其余部分，而且它的状态看得到。

**详细描述**

agent 为每个部件保存一个状态：不存在、启动中、运行中、失效、已放弃。失效的传感器每分钟重找一次，五次之后放弃。每个部件都编进去，用户不能关掉。

**笔记**

- 出处：[modules_cn.md](../design/modules_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)
- 还没做。没定的地方列在 [modules_cn.md](../design/modules_cn.md#还没定的) 里。

### RUN-7：安全停止按钮

**定义**

按下底板上的安全停止按钮，安全地关闭录像进程。

**详细描述**

暂无。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)
- 还没有设计：现在启动脚本会把退出的录像进程重新启动，就是 RUN-1 说的那样。

## 时间

### TIME-1：本地时间

**定义**

时间按本地时区显示和记录，包括夏令时，时区由镜像带着。

**详细描述**

镜像里没有时区数据库。它带着一个时区，写成一条 POSIX 字符串，两个程序都读它。

**笔记**

- 出处：[timezone_cn.md](../design/timezone_cn.md)
- 用两个带夏令时规则的时区试过。还没有板子在这样的时区里运行过。名字写在尖括号里的时区，agent 读不了。

### TIME-2：从电脑上对时

**定义**

可以从电脑上设置时间。

**详细描述**

`./ms time` 设置系统时间，并把它写进时钟。

**笔记**

- 出处：[timezone_cn.md](../design/timezone_cn.md)、[clocks_cn.md](../design/clocks_cn.md)
- 它需要 adb。之后没有东西校正时间：镜像里没有 ntpd。

### TIME-3：没有网络也保持时间

**定义**

板子没有网络也能保持时间：相信更好的那个时钟；没有可信时钟的板子，启动时的日期不早于镜像带着的那个日期。

**详细描述**

启动时，下面几项里第一个成立的来设置时间：底板上的 DS3231，它有应答而且时间有效；SoC 自己的时钟，它的时间不早于底线；底线，就是镜像带着的那个日期。由一个脚本来选，不是内核，因为同一个镜像带不带底板都要能运行。从外面设置的时间会写进两个时钟。

**笔记**

- 出处：[clocks_cn.md](../design/clocks_cn.md)、[issue 109](https://github.com/zhu30844/MotionSense/issues/109)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)
- 还没做。SoC 的时钟量出来一周大约漂两分钟。

### TIME-4：不用电脑对时

**定义**

没有电脑也没有网络的人也能设置时间。

**详细描述**

暂无。

**笔记**

- 出处：[clocks_cn.md](../design/clocks_cn.md#第一次对时)
- 想要，还没有设计。想到的最简单的办法是打开页面时由浏览器把时间发过来。

## 网络

### NET-1：以太网上用 DHCP 拿地址

**定义**

在以太网上，板子从网络里的 DHCP 服务器拿地址。

**详细描述**

暂无。

**笔记**

- 出处：[README](../../README_cn.md#使用)、[modules_cn.md](../design/modules_cn.md#网口的备用地址)
- 板子在以太网上不分配地址。

### NET-2：USB 线上是一块网卡

**定义**

用 USB 线连到电脑或手机时，板子是一块地址固定的网卡，并给对端分配地址。

**详细描述**

板子在 `172.32.0.93`。对端从十个地址里拿到一个，租约里没有路由器也没有 DNS 服务器，所以对端自己上网的路不受影响。网卡是 NCM，Linux、macOS、Windows 11 和 Android 都认。线拔了再插回去，大约两秒后板子重新出现在总线上。

**笔记**

- 出处：[usb-network_cn.md](../design/usb-network_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)
- 在 Linux 上试过，Android 上手动试过。macOS 和 Windows 没试过。

### NET-3：硬件地址不变

**定义**

板子的硬件地址，以太网的和 USB 的，每次启动都一样，重新烧镜像之后也一样。

**详细描述**

每个地址都从芯片的序列号算出来。以太网地址放在 vendor storage 里，升级和重新烧录都不写它。工厂写在那里的地址，以及标记为手动选定的地址，不去动。

**笔记**

- 出处：[ethernet-address_cn.md](../design/ethernet-address_cn.md)、[usb-network_cn.md](../design/usb-network_cn.md)
- 从底板上的芯片取地址属于 PLAT-4。

### NET-4：没人应答时用固定地址

**定义**

以太网上没有 DHCP 服务器应答时，板子取一个固定地址，这样直接用网线连它、手动设了地址的电脑能连上。

**详细描述**

地址是 `10.93.0.1`，掩码 `255.255.255.0`。板子在以太网上仍然不分配地址。每块板子都是同一个地址，所以两块接在同一个没有 DHCP 服务器的交换机上会冲突；这个地址要写进手册，印在标签上。

**笔记**

- 出处：[modules_cn.md](../design/modules_cn.md#网口的备用地址)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)
- 还没做，也没试过。

### NET-5：Wi-Fi

**定义**

通过 Wi-Fi 连上板子，作为客户端或者热点。

**详细描述**

临时方案：按下网络按钮，开一个十分钟的热点，通过它只能连到摄像头。密码是每台设备各自的默认值，印在标签上；OLED 显示一个能加入这个热点的二维码。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#网络按钮临时方案)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)
- 这些都还没做，也可能会变。它要等 Wi-Fi 卡。网络按钮暂时留在 2.0 之后。

### NET-6：带序列号的主机名

**定义**

板子的主机名以芯片序列号的四个字符结尾，好让外壳上的标签对得上。

**详细描述**

暂无。

**笔记**

- 出处：[decisions_cn.md](../roadmap/decisions_cn.md#还没定的)
- 还没做。

## 升级

### UPD-1：用一个包升级

**定义**

运行中的板子，通过 HTTP 发给它一个包就能升级。

**详细描述**

包是一个普通的 tar：一份清单、校验和，以及最多四个镜像。它作为请求体发到 `PUT /api/update`。板子应答之后重启，由 recovery 系统把镜像写进去。

**笔记**

- 出处：[updates_cn.md](../design/updates_cn.md)、[api_cn.md](../web/api_cn.md#接口)

### UPD-2：升级不怕掉电

**定义**

升级过程中任何时候掉电，板子都还能启动，并把升级做完。

**详细描述**

让板子进 recovery 的那个标记最后才清，所以掉了电的刷写会从头再来。引导加载程序从来不写。recovery 自己是在运行中的系统里重写的，在设任何标记之前。

**笔记**

- 出处：[updates_cn.md](../design/updates_cn.md)
- 试过在写根文件系统时拔电。没覆盖到的：新系统完整刷进去了却启动不了，这种情况要通过 USB 重新烧录。

### UPD-3：不对的包被拒绝

**定义**

给别的板子的包、损坏的包、带着不许写的部分的包，在擦除任何东西之前就被拒绝。

**详细描述**

一个包要检查两次：重启之前由运行中的系统查，擦除之前由 recovery 再查。被拒绝的包会删掉，原因返回给发送的人。

**笔记**

- 出处：[updates_cn.md](../design/updates_cn.md)
- 包没有签名。

### UPD-4：看得到版本

**定义**

板子说明自己运行的是哪个版本，这样能看出升级有没有成功。

**详细描述**

它在 `/api/status` 里，也在状态页上。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#升级)、[updates_cn.md](../design/updates_cn.md)

### UPD-5：为升级准备的分区表

**定义**

升级需要的分区表在 2.0 发布之前就位，以后的版本不会为了它要求重新烧录。

**详细描述**

它有 `misc`、`recovery`，以及一个放得下最大可能的升级包的 `userdata`。

**笔记**

- 出处：[partitions_cn.md](../design/partitions_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#升级)

### UPD-6：不登录不能升级

**定义**

不登录就不能升级板子。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#升级)、[updates_cn.md](../design/updates_cn.md)
- 现在任何能连到 agent 的人都能刷这块板子。它靠的是 BE-8。

## 谁能进来

### ACC-1：登录

**定义**

登录把网络上的人挡在外面。

**详细描述**

它不打算挡住能碰到板子的人：他们可以拔卡，也可以重新烧录。密码的哈希和会话放在板子上。忘了密码由 STO-5 解决。

**笔记**

- 出处：[events_cn.md](../design/events_cn.md#东西放在哪)、[milestones_cn.md](../roadmap/milestones_cn.md#功能)、[README](../../README_cn.md#适用范围)
- 在那之前，任何能连到板子的人都能看，也能刷它；README 说只在自己掌控的网络里用。它靠的是 BE-8。

## 运行在什么上

### PLAT-1：Pro Max

**定义**

镜像运行在 Luckfox Pico Pro Max 上：RV1106，256 MB SPI NAND。

**详细描述**

暂无。

**笔记**

- 出处：[README](../../README_cn.md#要求)、[partitions_cn.md](../design/partitions_cn.md)

### PLAT-2：带不带底板同一个镜像

**定义**

同一个镜像在带底板的核心板上和不带底板的核心板上都能运行。

**详细描述**

暂无。

**笔记**

- 出处：[clocks_cn.md](../design/clocks_cn.md#在用户空间里选)、[modules_cn.md](../design/modules_cn.md#还没定的)
- 镜像怎么知道该不该指望底板上的部件，还没有定。

### PLAT-3：板级文件

**定义**

板子上有什么，由镜像里的一个文件声明；程序在每块板子上都一样。

**详细描述**

这个文件是 `/etc/motionsense/board.json`，只读。它和用户的配置是分开的：一个说板子上有什么，另一个说用户要什么。

**笔记**

- 出处：[board-file_cn.md](../design/board-file_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#板子)

### PLAT-4：底板上的东西都用上

**定义**

底板上的所有东西都用上。

**详细描述**

也就是云台的两个舵机、OLED、温湿度传感器、时钟、带硬件地址的芯片、第二个卡槽、安全停止按钮、指示灯和输入电压。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#底板)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)
- agent 现在一样都还没有驱动。有些部件有自己的需求：舵机是 FE-9 和 BE-7，传感器是 FE-10 和 BE-9，时钟是 TIME-3，安全停止按钮是 RUN-7。网络按钮归 NET-5。

### PLAT-5：Pico Ultra

**定义**

支持 Luckfox Pico Ultra，作为单独的一个产品，带音频。

**详细描述**

暂无。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#luckfox-pico-ultra)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)
- 它没有底板。

### PLAT-7：屏幕、麦克风和扬声器

**定义**

支持四寸屏幕、麦克风和扬声器。

**详细描述**

屏幕是一个独立的进程，由运动唤醒。扬声器用来放提示音、问候音和报警音。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#功能)
- 这三样都不在底板上。

## 开发它

### DEV-1：没有板子也能做页面

**定义**

没有板子也能做页面。

**详细描述**

真正的录像进程和真正的 agent 在电脑上运行，产生板子格式的数据。模拟器模仿的是流程，不是板子。

**笔记**

- 出处：[milestones_cn.md](../roadmap/milestones_cn.md#开发)

### DEV-2：镜像在 Linux 上构建

**定义**

镜像在 x86-64 的 Linux 电脑上构建，用 SDK fork 带的容器。

**详细描述**

暂无。

**笔记**

- 出处：[README](../../README_cn.md#构建)、[build-and-flash_cn.md](../manual/build-and-flash_cn.md)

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
