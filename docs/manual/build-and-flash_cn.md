# 构建并烧录镜像

[English](build-and-flash.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

```bash
git clone --recurse-submodules git@github.com:zhu30844/luckfox-pico-sdk.git
cd luckfox-pico-sdk
printf '9\n15\n' | ./build.sh lunch     # hardware "custom" -> MotionSense
./build.sh                              # ~20 min cold, minutes warm

adb reboot loader                       # put the board in maskrom/loader mode
./rkflash.sh update
```

`upgrade_tool` 在某些主机上会段错误，而在 devcontainer 内运行正常，所以如果 `./rkflash.sh` 崩溃，就在 devcontainer 内烧录。打不开板子时它同样会段错误：Maskrom 模式下的 USB 节点是 `root:root` 0664，除非主机上有 udev 规则，所以 devcontainer 里的 `dev` 在 `root` 组里。

`update` 才是可用的路径。不要用 `rkflash.sh` 的单分区目标（`boot`、`rootfs`、`oem` 等）：照原样用会以 "parameter is invalid" 失败，想办法让它写进去则会让板子丢掉上面的东西。见[*仅重新烧录应用*](push-to-a-board_cn.md#仅重新烧录应用)。

镜像为 `output/image/update.img`，另有一份带时间戳的副本位于 `IMAGE/IPC_SPI_NAND_BUILDROOT_RV1106_MOTIONSENSE_<date>_RELEASE_TEST/`。

submodule 嵌套两层——本应用在 SDK 之下，media-server 在本应用之下——因此 `--recurse-submodules` 不可省略。对已有的检出：`git submodule update --init --recursive`。

SDK fork 里有一个把这些都配好的 devcontainer；见 [README](../../README_cn.md#开发容器) 的*开发容器*一节。

该板级配置不在 `./build.sh lunch` 的编号菜单中——那个列表硬编码在 `build.sh` 里。通过最后一项 `custom` 选择它，该项列出所有匹配 `BoardConfig_*/BoardConfig*.mk` 的文件。如果增删板级配置，索引（上文中的 15）会变化。
