# MotionSense

[English](README.md) | 简体中文

最后编辑：2026-12-20

> **状态。** 要使用 MotionSense，请用 [v1 的发布版本](https://github.com/zhu30844/MotionSense/releases)，或者切到 [`1.x` 分支](https://github.com/zhu30844/MotionSense/tree/1.x)。`main` 分支正在向 2.0 重构，在 2.0 发布之前不保证功能可用。

面向 Luckfox Pico Pro Max（Rockchip RV1106，Ultra 的适配排在 2.0 之后）的运动触发录像程序。把 H.264 以 HLS 形式录到 SD 卡上，通过 WebRTC 提供实时画面、通过 HTTP 提供回放界面，并把运动事件记录到 SQLite。

## 这个仓库里有什么

两样东西。

**这个程序**，本页后面讲的都是它：做什么用，怎么用，怎么构建。

**在 Luckfox Pico SDK 上把它做出来所花的功夫**，写成了不用这个程序也能拿去用的样子，给手上是同一颗芯片的人：

- [docs/blog/](docs/blog/README_cn.md)：一篇文章讲一个问题，有方法、它在 SDK 源码里的位置、有哪些坑、怎么检查。把自己的应用放进 SDK 的构建，改分区表，通过 recovery 升级，让网络地址固定下来，CPU 调频，WiFi 热点。这些文章也有一个可检索的站点：<https://zhu30844.github.io/MotionSense/>。
- [docs/build/](docs/build/README_cn.md)：SDK 的构建是怎么运作的，Luckfox 在瑞芯微的基础上加了什么。
- [docs/devnotes/](docs/devnotes/README_cn.md)：按现象、原因、修复排列的 bug。
- [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk)：板级配置、设备树和开发容器，本仓库是它里面的一个 submodule。

这些都是在 Pico Pro Max 上做的：RV1106，SPI NAND。

## 用途

最初是为一台共用冰箱写的——看谁拿了什么。也可能适合其他同类场景：几个小时静止不动，偶尔几秒钟有运动，比如宿舍、储物柜、仓库通道、地下室。

- **快速看完一整天。** 空闲时段倍速回放，不用拖来拖去。
- **全速看那一刻。** 有运动时以高帧率录制和回放。
- **节约存储空间。** 空闲时每秒只录 1 帧，一天的录像不大。
- **看清动静在哪里。** 每次切到高帧率都会在进度条上留下一个标记。

## 截图

实时画面，带 OSD 时间戳和设备状态栏：

![实时画面](docs/img/Screenshot%20From%202026-09-05%2012-52-56.png)

历史记录：有录像的日期日历，按当天的运动量着色：

![运动日历](docs/img/Screenshot%20From%202026-09-05%2012-19-39.png)

回放某一天。进度条上的红色标记是切到高帧率的位置：

![回放](docs/img/Screenshot%20From%202026-09-05%2012-20-03.png)

## 功能

- **自适应帧率。** 空闲时以 1 fps 录制，检测到运动时以约 30 fps 录制。阈值、灵敏度和夜间模式均可配置。
- **HLS 录制。** 默认每个关键帧一个 `.ts`，按日期分目录存放，每天一个事件数据库，剩余空间不足时自动清理。
- **实时查看与回放。** 实时画面是经 WebRTC 传输的 H.264，录像按日期浏览；另有 `/api/status` 接口，报告运行时间、内存、负载、SoC 温度和最近一个有录像的日期。
- **OSD 时间戳**，同时叠加在录像和实时流上。

## 要求

- Luckfox Pico Pro Max，SPI NAND 启动
- 一张 **ext4** 格式的 SD 卡。不能带 `orphan_file` 特性——5.10 内核无法以读写方式挂载。见 [docs/design/sd-card_cn.md](docs/design/sd-card_cn.md)。
- 足够存下你想保留的录像的卡。剩余空间低于 `storage.disk_free_min_mb`（默认 2 GB）时，会删除最早的一天来腾空间；录像本身从不停止。
- x86-64 Linux 主机

## 使用

1. **烧录镜像。** 下载最新的镜像，用完整一键烧录的模式烧录到板载 SPI NAND，而不是 SD 卡。烧录方法见 [安装系统](https://wiki.luckfox.com/zh/Luckfox-Pico-RV1106/Getting-Started/Pico-Pro-Max/)。
2. **格式化 SD 卡为 ext4。** Windows 下可以用 [DiskGenius](https://www.diskgenius.cn/)，Linux 下可以用下面这套命令。

   先运行 `mke2fs -V` 看版本：1.47 及以上照抄即可；低于 1.47（例如 Ubuntu 22.04 自带的 1.46.5）时，去掉下面命令里第 4 步的 `-O ^orphan_file`，否则会报 `Invalid filesystem option set`。旧版本来就不会启用这个特性。

   ```bash
   # 1. 先确认是哪张卡，别选错盘
   lsblk -o NAME,SIZE,MODEL,MOUNTPOINTS

   # 2. 卸载卡上已挂载的分区
   sudo umount /dev/sdX?*

   # 3. 重新分区：MBR 分区表，整张卡一个分区
   sudo parted -s /dev/sdX mklabel msdos mkpart primary ext4 1MiB 100%

   # 4. 格式化成 ext4，不带 orphan_file
   sudo mkfs.ext4 -O ^orphan_file -m 0 -L MOTIONSENSE /dev/sdX1

   # 5. 验证：输出里不应该有 orphan_file
   sudo dumpe2fs -h /dev/sdX1 | grep -i features
   ```

3. **上电。** 插好 SD 卡和摄像头，接上网线，给板子上电。开机后会自动开始录像，无需任何配置。
4. **打开网页。** 在浏览器里打开 `http://<板子的 IP>/`，就能看到实时画面和回放。IP 取决于连接方式：
   - **网线接路由器**：板子通过 DHCP 获取 IP，可以在路由器的设备列表里找到它，也可以用 `adb shell ifconfig eth0` 查看。
   - **USB 线直连电脑**：板子的 USB 网卡固定为 `172.32.0.93`，电脑上新出现的那块网卡由板子分配地址。打开 `http://172.32.0.93/`。
   - **网线直连电脑**：没有路由器分配地址，需要手动配置 IP，方法见 Luckfox wiki 的 [离线通信](https://wiki.luckfox.com/zh/Luckfox-Pico-RV1106/Ethernet-Config/#1-%E7%A6%BB%E7%BA%BF%E9%80%9A%E4%BF%A1)。

## 整体结构

两个进程，按各自语言擅长的事情划分：

- **`MotionSense`**，C 语言，负责整条流水线——通过 Rockchip 的 rockit 驱动 ISP、编码器和 IVS 运动检测，把 HLS 和元数据数据库写到卡上。它和硬件之间没有任何中间层。
- **`motionsense-agent`**，Go 语言，负责网络——HTTP、界面、API。它从不碰 rockit，所以**没有 cgo**：用 `CGO_ENABLED=0` 构建的静态二进制，通过纯 Go 的 `modernc.org/sqlite` 读取数据库。以 root 运行时监听 80 端口，否则监听 3000。

两者通过 unix socket（`/tmp/motionsense-stream.sock`）通信，这让划分保持干净：守护进程挂掉不会带走 Web 界面，agent 重启也不会打断录像。

配置是 SD 卡上的一个 `config.json`。首次启动时守护进程按默认值写出，之后不再覆盖，所以一张空卡照样能录。各个键见 [docs/design/configuration_cn.md](docs/design/configuration_cn.md)。

`S99motionsense` 启动两个进程；镜像里没有原厂的 `rkipc` 程序。两个进程各自等待 SD 卡挂载，退出后会被重新启动；录制进程不再存下帧时，硬件看门狗会让板子复位。细节见 [docs/design/supervision_cn.md](docs/design/supervision_cn.md)。这个脚本随镜像一起安装，所以刷好的板子第一次开机就开始录像，无需安装、无需配置。

## 构建

这是 Luckfox SDK 里的一个应用，按 Rockchip SDK 的方式集成在 `project/app/motionsense`。下面这个 SDK fork 包含板级配置、设备树和开发环境，记得克隆整个 SDK：

**<https://github.com/zhu30844/luckfox-pico-sdk>**

从克隆到烧录的命令，见 [docs/manual/build-and-flash_cn.md](docs/manual/build-and-flash_cn.md)。

### 开发容器

devcontainer 在 **SDK fork** 里，不在本仓库——在 VS Code 里打开的是 `luckfox-pico-sdk`，不是 `MotionSense`。VS Code 会提示 *Reopen in Container*；镜像里带有交叉工具链、Go 和构建依赖，`LF_SDK`、`LF_TOOLCHAIN`、`LF_SYSROOT` 均已设置好。

修改这个应用，就是在那个工作区里修改 `project/app/motionsense`。直接在主机上构建也可以—— `./build.sh` 会自己把工具链加进 `PATH`——前提是装好了 SDK 的构建依赖。

[docs/manual/](docs/manual/README_cn.md) 里是要敲的命令：构建、烧录、连接板子、往板子上推文件、发布。[docs/build/](docs/build/README_cn.md) 讲构建的原理和 SDK 的结构。[docs/requirements/](docs/requirements/README_cn.md) 讲它必须做到什么，[docs/architecture/](docs/architecture/README_cn.md) 讲整体怎么划分。[docs/design/](docs/design/README_cn.md) 讲设备跑起来之后上面有什么。[docs/devnotes/](docs/devnotes/README_cn.md) 记的是在板子上干活学到的东西，包括那些看起来像别的问题的 bug。

## 已知问题

已知的问题记在 [issue](https://github.com/zhu30844/MotionSense/issues) 里。每一条写了看到了什么、已经知道什么，以及怎样才能把它定下来。

## 计划

见 [路线图](docs/roadmap/README_cn.md)。

## 参与

怎样报告问题、怎样提交改动，见 [CONTRIBUTING_cn.md](CONTRIBUTING_cn.md)。

## 适用范围

一个学习项目。没有按安全产品来构建、测试或审查，也不适合当安全产品用。

具体来说，在本仓库产出的镜像上：

- HTTP 接口没有认证，任何能访问 80 端口的人都能看实时流和全部录像。
- root 密码是默认的 `luckfox`。
- SD 卡上的录像和元数据数据库没有加密。
- 没有经过安全审查。

请只在你自己控制的局域网里使用，不要暴露到公网。

作者不承担任何责任。

## 许可证

软件采用 MIT 许可证：见 [LICENSE](LICENSE)。

`hardware/` 里的硬件设计，即底板和外壳，Copyright (c) 2026 ZIXUAN ZHU，采用 CERN Open Hardware Licence Version 2 - Permissive：见 [hardware/LICENSE](hardware/LICENSE)。如其第 5 节所述，它们不附带任何担保。

[docs/third-party/components_cn.md](docs/third-party/components_cn.md) 写明这两份许可证各自覆盖哪些路径，并列出树中两者都不覆盖的内容。

## 致谢

感谢 2023-2024 年住在 LY8 的 XMUM 的兄弟们，没有你们的激烈讨论就没有这个项目。
