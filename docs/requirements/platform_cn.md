# 运行在什么上

[English](platform.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`PLAT` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## PLAT-1：Pro Max

**定义。** 镜像运行在 Luckfox Pico Pro Max 上：RV1106，256 MB SPI NAND。

**详细描述。** 暂无。

**笔记。** 写在 [README](../../README_cn.md#要求)、[partitions_cn.md](../design/partitions_cn.md)。

## PLAT-2：带不带底板同一个镜像

**定义。** 同一个镜像在带底板的核心板上和不带底板的核心板上都能运行。

**详细描述。** 暂无。

**笔记。** 写在 [clocks_cn.md](../design/clocks_cn.md#在用户空间里选)、[modules_cn.md](../design/modules_cn.md#还没定的)。镜像怎么知道该不该指望底板上的部件，还没有定。

## PLAT-3：板级文件

**定义。** 板子上有什么，由镜像里的一个文件声明；程序在每块板子上都一样。

**详细描述。** 这个文件是 `/etc/motionsense/board.json`，只读。它和用户的配置是分开的：一个说板子上有什么，另一个说用户要什么。

**笔记。** 写在 [board-file_cn.md](../design/board-file_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#板子)。

## PLAT-4：底板上的东西都用上

**定义。** 底板上的所有东西都用上。

**详细描述。** 也就是云台的两个舵机、OLED、温湿度传感器、时钟、带硬件地址的芯片、第二个卡槽、安全停止按钮、指示灯和输入电压。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#底板)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)。agent 现在一样都还没有驱动。有些部件有自己的需求：舵机是 FE-9 和 BE-7，传感器是 FE-10 和 BE-9，时钟是 TIME-3，安全停止按钮是 RUN-7。网络按钮归 NET-5。

## PLAT-5：Pico Ultra

**定义。** 支持 Luckfox Pico Ultra，作为单独的一个产品，带音频。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#luckfox-pico-ultra)、[decisions_cn.md](../roadmap/decisions_cn.md#已经定的)。它没有底板。

## PLAT-7：屏幕、麦克风和扬声器

**定义。** 支持四寸屏幕、麦克风和扬声器。

**详细描述。** 屏幕是一个独立的进程，由运动唤醒。扬声器用来放提示音、问候音和报警音。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#功能)。这三样都不在底板上。
