# 前端

[English](front-end.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`FE` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。前端就是页面。它正在为 2.0 重做，所以这里每条需求都标为重构中。

## FE-1：直播页面

**定义。** 有一个页面实时播放实时画面。

**详细描述。** 画面是走 WebRTC 的 H264，在 `<video>` 元素里播放。手写页面上有，`/v2/` 下的 Vue 页面上也有。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#前端)、[api_cn.md](../web/api_cn.md#接口)。

## FE-2：日历

**定义。** 日历显示哪些天有录像，以及每天有多少活动。

**详细描述。** 一天的颜色表示它有多少活动：这一天的事件数，或者事件覆盖的时间。显示哪一个由页面决定。

**笔记。** 写在 [README](../../README_cn.md#截图)、[events_cn.md](../design/events_cn.md#汇总)。

## FE-3：回放一天

**定义。** 一天作为一段录像播放，每一段活动都标在进度条上。

**详细描述。** 页面显示的内容写在它的地址里，所以某一天可以收藏：`/#/playback/2026-11-22`。

**笔记。** 写在 [README](../../README_cn.md#用途)、[api_cn.md](../web/api_cn.md#页面)。按现在录像的做法，没法跳到某个钟点。见 [adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#局限)。

## FE-4：状态页

**定义。** 有一个页面显示板子的状态。

**详细描述。** 显示的值就是 BE-2 的那些。格式由页面来排：接口发的是原始值。

**笔记。** 写在 [README](../../README_cn.md#功能)、[api_cn.md](../web/api_cn.md#字段)。

## FE-5：一个 Vue 应用

**定义。** 页面是一个用 Vue 和 Vite 写的应用，手写页面有的功能它都有。

**详细描述。** 它的路由是 hash 路由，因为 agent 只提供文件，没有回退到 `index.html` 的处理。在取代手写页面之前，Vue 页面放在 `/v2/` 下。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#前端)、[api_cn.md](../web/api_cn.md#页面)。

## FE-6：日志页

**定义。** 有一个页面显示日志，同时显示安全模式和坏启动的次数。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#前端)、[supervision_cn.md](../design/supervision_cn.md)。现在还没有。安全模式和坏启动次数就是 RUN-4 里的那两样。

## FE-7：升级页

**定义。** 有一个页面可以发送升级包。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#升级)、[updates_cn.md](../design/updates_cn.md)。现在还没有。它要调用的接口已经有了：见 UPD-1。现在升级的结果是通过 adb 看的。

## FE-8：设置页

**定义。** 有一个页面让用户改设置。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#板子)、[api_cn.md](../web/api_cn.md#接口)。现在还没有，也还没有定：文档里只把它当作以后会有的东西提到。它要调用 BE-6。

## FE-9：在直播页面上操作云台

**定义。** 在直播页面上可以操作云台。

**详细描述。** 云台托着摄像头，有两个舵机：一个管水平转，一个管俯仰。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)。还没做。它调用 BE-7。

## FE-10：时间轴上的温湿度

**定义。** 记录下来的温度和湿度显示在回放的时间轴上。

**详细描述。** 暂无。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)。还没做。读数来自 BE-9。
