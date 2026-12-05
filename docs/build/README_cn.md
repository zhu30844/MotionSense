# MotionSense 是怎么构建的

[English](README.md) | 简体中文

最后编辑：2026-12-05

MotionSense 的目标硬件是 Luckfox Pico Pro Max（Rockchip RV1106，SPI NAND）。它作为 Luckfox SDK 内的一个应用进行构建，位于该 SDK 一个 fork 中的 `project/app/motionsense`：

- SDK fork：<https://github.com/zhu30844/luckfox-pico-sdk>
- 本仓库是它的一个 submodule。

构建产物有两个：C 守护进程 `MotionSense`，以及 `agent/` 下的 Go HTTP UI/API `motionsense-agent`。两者都安装到 `/oem/usr/bin`，并由同一个 init 脚本启动。

这个文件夹讲构建的原理和 SDK 的结构。要敲什么命令，从构建并烧录镜像，到往运行中的板子上推文件，再到发布，在 [`manual/`](../manual/README_cn.md) 下。镜像跑起来之后是什么样子，从设备上各样东西的位置到分区和升级，在 [`design/`](../design/README_cn.md) 下。

## 索引

TODO

---

由 Claude（Opus 5）根据 SDK 源码及在 Luckfox Pico Pro Max 上的测试编写。由 ZIXUAN ZHU 审阅。
