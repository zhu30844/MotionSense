# 板级配置

[English](board-configuration.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-05

产品专用配置位于 SDK fork 中的独立目录，不改动上游 Luckfox 文件：

```
project/cfg/BoardConfig_MotionSense_Pro_Max/
├── BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk
├── motionsense-oem-pre.sh                    oem trimming for this board only
├── motionsense-rootfs-post.sh                rootfs trimming for this board only
└── overlay/
    └── overlay-motionsense/etc/
        ├── motionsense/board.json
        ├── hostname, hosts, issue            the board's name
        └── TZ

sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts
sysdrv/tools/board/buildroot/motionsense_defconfig
```

这些符号链接不可或缺。`post_overlay()` 和 pre-build hook 相对于板级配置自身所在目录解析名称，且 `post_overlay()` 用 `[ -d ]` 做判断，会静默跳过缺失的 overlay。没有这些链接，构建仍会成功，但镜像中会缺少 vendor 的 init 脚本。

## 设备树

`rv1106g-motionsense-pro-max.dts` include vendor 的 `rv1106-luckfox-pico-pro-max-ipc.dtsi`，只覆盖不同之处，因此从不修改 vendor dts。添加 `.dts` 无需修改 Makefile：内核通过通用的 `%.dtb` 模式规则，经 `make <name>.img` 构建它，而 vendor 的 luckfox dts 文件也都没有在 `arch/arm/boot/dts/Makefile` 中注册。

它还修正了 vendor dts 的问题：其中 sdmmc 节点把属性拼写成 `max-freqency`；该拼写会被忽略，控制器从 `rv1106.dtsi` 继承 `max-frequency = <200000000>`。
