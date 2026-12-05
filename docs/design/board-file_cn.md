# 板级文件

[English](board-file.md) | 简体中文

[docs](../README_cn.md) / [design](README_cn.md)

最后编辑：2026-12-05

`/etc/motionsense/board.json` 声明这块板子有什么。两个程序都读它；`MS_BOARD_FILE` 可以指定另一个文件，`scripts/pcsim.sh` 就是这样在 PC 上运行它们的。

```json
{
  "name": "luckfox-pico-pro-max",
  "storage": {
    "root": "/mnt/sdcard",
    "removable": true
  }
}
```

| 键 | 含义 | 缺失时 |
|---|---|---|
| `name` | 这是哪块板子。升级包里写的必须是同一个名字。 | 不接受任何升级包 |
| `storage.root` | 录像、配置和日志的存放位置。`DCIM/` 和 `MotionSense/` 建在它下面。 | `/mnt/sdcard` |
| `storage.removable` | 根目录是一个可能不存在的挂载点。挂载之前不写任何东西。 | `true` |

文件不存在等同于空文件。这个文件属于镜像，放在板子的 `overlay-motionsense` 里，不属于应用：应用在每块板子上都相同。
