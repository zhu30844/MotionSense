# 时区

[English](timezone.md) | 简体中文

[docs](../README_cn.md) / [design](README_cn.md)

最后编辑：2026-12-11

镜像中没有 zoneinfo 数据库，因此命名时区无法解析。`overlay-motionsense/etc/TZ` 存放一个 POSIX 时区字符串，uclibc 会直接读取：

```
AWST-8
```

符号与名称给人的印象相反：`AWST-8` 表示 UTC+8。它和该目录下的其他内容一样经由 `RK_POST_OVERLAY` 进入镜像，因此打包时无需额外步骤。

没有它，设备运行在 UTC 上，OSD 时间戳和录制开始时间——两者都调用 `localtime()`——都会偏差相应的时差。

带夏令时规则的字符串，例如 `CET-1CEST,M3.5.0,M10.5.0/3`，两个程序都会遵守。守护进程和 busybox 通过 uclibc 得到它。Go 只读 `TZ` 变量和 `/etc/localtime`，不认识 `/etc/TZ`，所以 agent 在 `agent/localtime.go` 里自己读这个文件，把字符串作为一个没有任何切换记录的时区文件的尾部交给 Go 自己的时区代码，Go 正是从那里取规则的。2026-12-11 用这个字符串和 `AEST-10AEDT,M10.1.0,M4.1.0/3` 核对过，取每次切换的前一秒和当秒：Pro Max 上的 `date` 和 agent 的测试给出相同的本地时间。还没有板子在这样的时区里运行过。名称写在尖括号里的时区，如 `<+08>-8`，agent 不读，它会停留在 UTC。

时钟本身在启动时来自 RTC，之后没有任何东西去校正它：镜像里没有 ntpd。`./ms time` 会从电脑设置时钟和 RTC。RTC 电池耗尽时冷启动，录像会记在时钟当时的那个日期下。用上底板的时钟之后拿什么来取代这一点，见 [clocks_cn.md](clocks_cn.md)。
