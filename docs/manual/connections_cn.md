# 连接

[English](connections.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

三种同时使用。它们各自独立地失效，这正是同时保留它们的价值所在。

| 链路 | 用途 |
|---|---|
| 以太网 | 预览和 API。速度快，且不受任何干扰 USB 的因素影响。 |
| USB（adb） | 烧录、`adb reboot loader`、推送二进制文件、shell。 |
| 串口（CP210x，115200） | 内核日志，以及在另外两种都失效时仍然可用的 shell。 |

串口控制台不只是用来看日志。当 rootfs 无法读取时，它是唯一剩下的通道：SPI NAND 控制器超时的那次，`/bin/login` 本身都无法执行，ssh 和 adb 都不可用，而控制台仍在输出。

以太网还可以用来再次确认设备是否存活。adb 报告 `offline` 并不代表板子已经宕机——见下文。

## 杀掉守护进程后 adb 变为 offline

在 adb 1.0.41 上反复观察到：执行 `killall -9 MotionSense` 后，USB 重新枚举，主机上的 adb server 保留了一个失效的句柄。`adb devices` 显示 `offline`，而板子仍能正常响应 HTTP。

恢复方法是 `adb kill-server`，或者等待——它经常会自行恢复。

同一次重新枚举会改变 USB 网络接口的 MAC，因此主机会创建一个*新的* netdev（`enxAAAA` → `enxBBBB`），之前在旧接口上配置的 IPv4 地址随之消失。如果 USB 网络不通，先用 `ip -br addr` 检查接口是否改名，再考虑是不是设备的问题。
