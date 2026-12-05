# MotionSense 是怎么构建的

[English](README.md) | 简体中文

最后编辑：2026-12-05

MotionSense 的目标硬件是 Luckfox Pico Pro Max（Rockchip RV1106，SPI NAND）。它作为 Luckfox SDK 内的一个应用进行构建，位于该 SDK 一个 fork 中的 `project/app/motionsense`：

- SDK fork：<https://github.com/zhu30844/luckfox-pico-sdk>
- 本仓库是它的一个 submodule。

构建产物有两个：C 守护进程 `MotionSense`，以及 `agent/` 下的 Go HTTP UI/API `motionsense-agent`。两者都安装到 `/oem/usr/bin`，并由同一个 init 脚本启动。

这个文件夹讲构建的原理和 SDK 的结构。要敲什么命令，从构建并烧录镜像，到往运行中的板子上推文件，再到发布，在 [`manual/`](../manual/README_cn.md) 下。镜像跑起来之后是什么样子，从设备上各样东西的位置到分区和升级，在 [`design/`](../design/README_cn.md) 下。

## 索引

| 文档 | 讲什么 |
|---|---|
| [构建链](build-chain_cn.md) | `./build.sh` 怎么走到这个应用，`build_firmware` 拿产物做了什么，镜像里的文件归谁 |
| [Luckfox 在 Rockchip SDK 之上添加的内容](luckfox-additions_cn.md) | 厂商的 hook、脚本和 overlay，以及它们在这个镜像里各自的去向 |
| [构建并行度](parallelism_cn.md) | buildroot 为什么一次只构建一个 package，哪个设置能改变它，实测结果如何 |
| [Go agent](go-agent_cn.md) | 构建 agent 用的参数，以及每个参数为什么在那里 |
| [依赖来源](dependencies_cn.md) | Rockchip 的库、media-server，以及向 buildroot 要的 package |
| [板级配置](board-configuration_cn.md) | 产品在 SDK fork 里自己的那个目录，以及它的设备树 |
| [无法迁出的上游改动](upstream-deltas_cn.md) | 原地修改的那些厂商文件，和上游同步时要手工合并 |

---

由 Claude（Opus 5）根据 SDK 源码及在 Luckfox Pico Pro Max 上的测试编写。由 ZIXUAN ZHU 审阅。
