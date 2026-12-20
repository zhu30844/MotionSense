# 无人值守

[English](unattended.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`RUN` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## RUN-1：退出的程序重新启动

**定义。** 程序退出了就重新启动。

**详细描述。** 启动脚本给每个程序跑一个循环，程序退出两秒后把它重新启动。停止服务时先结束循环，所以升级过程中不会有东西又冒出来。

**笔记。** 写在 [supervision_cn.md](../design/supervision_cn.md)。

## RUN-2：录像卡住就复位

**定义。** 录像进程不再存帧时，不管什么原因，大约 45 秒内复位板子。

**详细描述。** 录像进程只在有帧存下去的时候才喂硬件看门狗，所以进程卡死、采集停住、卡被堵住，结果都一样。正常停止会解除它。

**笔记。** 写在 [supervision_cn.md](../design/supervision_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#看过之后保持原样的)。录像进程收尾的时候看门狗仍然上着膛，所以退出途中崩溃的录像进程也会让板子复位。这一点看过之后保持原样：[issue 100](https://github.com/zhu30844/MotionSense/issues/100)。

## RUN-3：只有录像能复位板子

**定义。** 只有录像可以复位板子：页面卡死、某个部件失效、网络断了，都不会。

**详细描述。** agent 从不碰看门狗。板子绝不为了恢复网络而复位，所有接口都断了也一样：录像还在继续，复位会丢掉一截。

**笔记。** 写在 [supervision_cn.md](../design/supervision_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[modules_cn.md](../design/modules_cn.md#两类故障)。

## RUN-4：一直失败的板子保持能连上

**定义。** 录像进程一直失败的板子不再重试，并且保持能连上，好让人查看和升级。

**详细描述。** 连续五次退出，每次都在启动后一分钟内，就重启板子。每次启动计一次数，录像进程运行满五分钟把计数清零。启动时发现计数超过五，就只启动 agent，不启动录像进程，这就是安全模式。下次重新上电再试。

**笔记。** 写在 [supervision_cn.md](../design/supervision_cn.md)。

## RUN-5：录像和网页各坏各的

**定义。** 录像进程和网页界面各坏各的：任何一个都能停下或重启，不影响另一个。

**详细描述。** 它们是两个程序，中间只有一个套接字，上面只走实时画面。录像不经过它。

**笔记。** 写在 [README](../../README_cn.md#整体结构)、[device-layout_cn.md](../design/device-layout_cn.md#启动过程)。

## RUN-6：缺了部件不拖住其余部分

**定义。** 板子上没有的部件，或者失效了的部件，不拖住其余部分，而且它的状态看得到。

**详细描述。** agent 为每个部件保存一个状态：不存在、启动中、运行中、失效、已放弃。失效的传感器每分钟重找一次，五次之后放弃。每个部件都编进去，用户不能关掉。

**笔记。** 写在 [modules_cn.md](../design/modules_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)。还没做。没定的地方列在 [modules_cn.md](../design/modules_cn.md#还没定的) 里。

## RUN-7：安全停止按钮

**定义。** 按下底板上的安全停止按钮，安全地关闭录像进程。

**详细描述。** 暂无。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)。还没有设计：现在启动脚本会把退出的录像进程重新启动，就是 RUN-1 说的那样。
