# SD 卡

[English](sd-card.md) | 简体中文

[docs](../README_cn.md) / [design](README_cn.md)

最后编辑：2026-12-05

**文件系统不得使用 `orphan_file`。** e2fsprogs 1.47 及更高版本默认启用它。它占用 ext4 ro_compat 第 16 位，而这个 5.10 内核不支持该特性，因此卡会以只读方式挂载，而要求读写挂载的自动挂载规则会失败。`/mnt/sdcard` 永远不会出现，守护进程一直等待存储而不录制。要清除该特性，在 PC 上执行：

```bash
sudo e2fsck -f /dev/sdX1
sudo tune2fs -O ^orphan_file /dev/sdX1
```

**卡可能需要重试才能完成枚举。** 在本开发板上，它并不总是在第一个探测频率下响应：

```
mmc_host mmc1: Bus speed (slot 0) = 400000Hz
mmc1: error -110 whilst initialising SD card
mmc_host mmc1: Bus speed (slot 0) = 300000Hz
mmc1: new high speed SDXC card at address 59b4
```

因此 `rv1106g-motionsense-pro-max.dts` 去掉了 vendor 的 `non-removable`。设置该属性时，内核核心只在 probe 时扫描一次，忽略卡检测引脚且从不重试，使启动时的失败成为永久性的；重新插拔卡也不会产生任何事件。

总线速度上限为 SD High Speed，50MHz——`no-1-8-v` 排除了需要 1.8V 信号的 UHS 模式。在一张 119GiB SDXC 卡上测得：

| | |
|---|---|
| 顺序读 | 22.1 MB/s |
| 顺序写 | 19.0 MB/s |
| 4K 随机读 | 中位数 0.70 ms |
| 4K 同步写 | 中位数 9.4 ms，p95 15 ms，最差 32 ms |

以几 Mbps 录制只占用带宽的一小部分。如果元数据数据库以 `PRAGMA synchronous=FULL` 提交，则同步写延迟适用。
