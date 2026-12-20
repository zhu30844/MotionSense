# 录像

[English](recording.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`REC` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## REC-1：上电就录

**定义。** 烧好的板子，插着卡和摄像头，上电就开始录，不用装任何东西，也不用配置。

**详细描述。** 两个程序都在镜像里，开机就启动。它们各自等存储出现，等多久都行。之后录像进程建好自己的目录，没有配置文件就按默认值写一份。

**笔记。** 写在 [README](../../README_cn.md#使用)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程)。

## REC-2：一天是一段录像

**定义。** 一天是一段连续的录像：两次活动之间的内容一点都不丢。

**详细描述。** 有东西动才开始录一段的做法，会丢掉两段之间发生的事，丢掉每一段的开头，还留下很多短文件。这里一整天是一条码流，新的一天开一个新的播放列表。

**笔记。** 写在 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#问题)。

## REC-3：静止时低帧率，运动时全帧率

**定义。** 画面静止时按低帧率录，回放时是加速的；有东西在动时按全帧率录，回放是实时的。

**详细描述。** 出厂时低帧率是每秒 1 帧，全帧率是 30 帧，所以静止的一段回放起来比实际快 30 倍。两个值都在配置里，是 `ivs.fps_low` 和 `ivs.fps_high`。静止的一小时占的存储大约是运动一小时的三十分之一：按出厂码率，名义上是 60 MB 对 1.8 GB，这是编码器的目标值，不是量出来的文件大小。

**笔记。** 写在 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#时间轴模型)、[README](../../README_cn.md#用途)。一个动作的开头会丢，最多约一秒：检测需要时间，而更早的帧没有留着。见 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#局限)。

## REC-4：一个动作完整录下来

**定义。** 一个动作完整地按全帧率录下来：只有在合并间隔内没有任何东西动过，帧率才降回去。

**详细描述。** 合并间隔是 5 秒，可以改。有运动，事件开始，帧率升到全帧率；间隔内又有运动，两者都继续；整个间隔里没有运动，两者都结束。所以每个事件的结尾都有几秒按全帧率录的静止画面，能看到后来怎样了；一个人站着不动一小时不算一个事件。事件在哪里结束和帧率什么时候变，是同一个决定。

**笔记。** 写在 [events_cn.md](../design/events_cn.md#事件)、[issue 78](https://github.com/zhu30844/MotionSense/issues/78)。现在是第一帧静止就降回去，所以一个动作被录成几截。合并间隔取代 `ivs.motion_debounce_ms`。

## REC-5：画面里的时间

**定义。** 日期和时间烧进画面，录像和实时画面都有。

**详细描述。** 它是本地时间。字号、边距和放在哪个角都在配置里，是 `osd.font_size`、`osd.margin` 和 `osd.position`。它是录像里每一帧唯一带着的钟点。

**笔记。** 写在 [README](../../README_cn.md#功能)、[configuration_cn.md](../design/configuration_cn.md)、[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#局限)。

## REC-6：活动存成事件

**定义。** 每一段活动存成一个事件：一个带类型的时间区间，什么时候开始、什么时候结束，以及它在录像里的位置。

**详细描述。** 目前唯一的类型是运动。时间是 UTC，以毫秒计。每个事件带着自己在录像里的位置，因为静止的部分被压缩了，进度条上的位置不是钟点的线性函数。事件留了一段自己的文本，给以后的类型写它要说的东西。帧号和各种计数不存。午夜会结束一个事件，运动还在继续的话就开始一个新的。

**笔记。** 写在 [events_cn.md](../design/events_cn.md#存什么)、[events_cn.md](../design/events_cn.md#打断)。现在是有运动时大约每秒存一个标记，没有开始，没有结束，也没有钟点。

## REC-7：掉电只丢一个分段

**定义。** 掉电最多丢掉正在写的那一个分段。

**详细描述。** 一个分段是一个图像组，出厂是 60 帧：有东西在动时是 2 秒，画面静止时最多是实际一天里的一分钟。还没切出来的分段放在内存里。

**笔记。** 写在 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#分段与-gop)。

## REC-8：掉电时没结束的事件补上结尾

**定义。** 掉电时还没结束的事件，在下次启动时补上结束时间。

**详细描述。** 事件在开始时写入，没有结束时间，结束时再把它补上。掉电之后，录像进程用录像实际录到的位置补上缺的结束时间，这个位置由播放列表给出。

**笔记。** 写在 [events_cn.md](../design/events_cn.md#打断)。

## REC-9：卡满了也继续录

**定义。** 存储满了录像也不停：剩余空间低于设定值时删掉最早的一天。

**详细描述。** 这个值是 `storage.disk_free_min_mb`，出厂是 2 GB。每隔 `storage.cleanup_every_ts` 个分段看一次剩余空间，出厂是 20。删录像按整天删。

**笔记。** 写在 [README](../../README_cn.md#要求)、[configuration_cn.md](../design/configuration_cn.md)。

## REC-10：没有存储就什么都不写

**定义。** 没有挂载存储时，不往任何地方写；存储出现后开始录。

**详细描述。** 板级文件说明存储在哪里，以及它可能不在。卡不在时，录像绝不能写进闪存。录像进程等多久都行，等的时候看门狗没有上膛。

**笔记。** 写在 [board-file_cn.md](../design/board-file_cn.md)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程)、[supervision_cn.md](../design/supervision_cn.md)。

## REC-11：设置在一个文件里

**定义。** 用户能改的东西，录像、检测、时间戳和清理，都在一个文件里；没有这个文件的板子按默认值录。

**详细描述。** 这个文件是 `config.json`。没有时录像进程按默认值写一份，启动时读一次。缺的键取默认值。类型不对的值被忽略，日志里有一条警告。不是合法 JSON 的文件原样留着，用默认值。

**笔记。** 写在 [configuration_cn.md](../design/configuration_cn.md)。这个文件放在哪里要变：见 STO-4。

## REC-12：光线变化不触发

**定义。** 单是光线变化不会让录像切到全帧率。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#功能)。里程碑里写的是环境光照补偿或替代方案。

## REC-13：检测到人

**定义。** 用 NPU 检测画面里的人。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#功能)、[events_cn.md](../design/events_cn.md#事件)。人被预留为事件的又一种类型。
