# 开发笔记

[English](DEVNOTES.md) | 简体中文

最后编辑：2026-12-05

在这块板子上干活学到的东西。之所以记录下来，是因为每一条都花了时间才弄清：看起来像别的问题的 bug，CPU 的实际速度，以及至今没有解释的现象。怎么连接板子、怎么往上推文件、怎么重刷，在 [`manual/`](manual/README_cn.md) 里。

## 值得记住的 bug

下面每一条的表现都与其原因不同。

| 现象 | 原因 | 修复 |
|---|---|---|
| 构建在约 20 分钟后的 app 阶段失败，`output/image` 只生成了一半 | Go 通过运行 git 来写入 VCS 信息，当构建用户不是该检出目录的所有者时，git 会因 `safe.directory` 而失败 | `-buildvcs=false` — `70d750e` |
| `/mnt/sdcard` 始终不挂载，没有守护进程启动，也没有任何提示说明原因 | 卡上的 ext4 带有 `orphan_file`（e2fsprogs 1.47+）；5.10 内核无法以读写方式挂载它，而自动挂载规则要求读写 | `tune2fs -O ^orphan_file` — 见 design/sd-card_cn.md |
| 重新插拔时卡能被枚举，但启动时不能 | 厂商 dts 设置了 `non-removable`，因此内核核心只扫描一次，从不使用卡检测引脚；这张卡在第一个探测频率下不响应 | dts 中去掉该属性 — `c5aaf49be2`（SDK） |
| 一次会话的第一个 `.ts` 报 `MEDIA_ERR_DECODE` 失败，之后的都能播放 | 编码器不一定首先返回 IDR，而 libhls 会用收到的任何帧开启分段，导致第一个分段没有 SPS/PPS | 丢弃帧直到第一个关键帧 — `ab8af80` |
| 守护进程启动即退出，报 `can't load library 'librockchip_mpp.so.1'`，而该文件存在 | RPATH 能解析守护进程自身的 NEEDED 条目，但解析不了 `librockit.so` 的 | 在 init 脚本中设置 `LD_LIBRARY_PATH` — `aaf319bb67`（SDK） |
| 点击过去的日期返回 500 和 JSON 解析错误 | 当天没有 `EventLogs.db`；`mode=ro` 在文件不存在时失败 | 空的日期返回 200 且无分段 — `dc48835` |
| 画面角标显示“Streaming”，但画面是黑的 | `<img>` 仍持有随守护进程一起断开的连接；`src` 没有变化，因此浏览器认为它已加载 | 用新的查询字符串重新请求 — `74beb6d` |
| 每次启动一两分钟后时钟快了八小时，而 RTC 始终正确 | rkipc 自带 NTP 客户端（`[network.ntp] enable = 1`，60 s），会把时区加到收到的 UTC 上，再让 busybox 把结果当作 UTC 写回。S99 中的 `RkLunch-stop.sh` 无法阻止它：RkLunch 通过一个在后台运行、先等待 /userdata 的 `post_chk` 启动 rkipc，因此 stop 调用在该进程存在之前就已执行 | 在 oem hook 中移除 rkipc 及其 ini 文件 — `529f3537f6`（SDK） |
| 在本地午夜到 08:00 之间，状态卡片把昨天显示为最后一次录像，而今天的分段就在卡上 | Go 读取 TZ 和 /etc/localtime，从不读取 /etc/TZ，而镜像中没有 zoneinfo，因此 time.Local 为 UTC，而守护进程用本地时间命名目录。于是今天的目录在排序上超前于 Go 认为的“今天”，被防未来日期的检查丢弃 | agent 将 /etc/TZ 解析为 time.Local — `8a2ee60` |
| 刚烧录、插着空白卡的板子显示“Failed to load motion data”，连接被直接断开而不是得到响应 | agent 在启动时以 mode=ro 打开 VideoMetadata.db，文件不存在时失败；守护进程只在第一个分段时才创建它，由此产生的 nil *Storage 传到了处理函数中并被解引用 | 首次使用时再连接，文件不存在时返回空日历 — `dceebcc` |
| 开机后只有 agent 在跑，预览永远转圈，`/api/status` 里 `frameFlow:false`，守护进程日志停在 `sqlite exec: database is locked` → `storage_init failed` | 两个进程开机同时打开 `VideoMetadata.db`，agent 带 5 s busy_timeout，守护进程没有，碰到锁立刻 `SQLITE_BUSY`，退出后无人重启 | 守护进程打开数据库时也设 `sqlite3_busy_timeout(5000)` |
| `/sys/devices/system/cpu/cpufreq/` 是空的，CPU 时钟从不变化，而 cpufreq 的驱动都编进了内核 | 厂商 dts 给固定稳压器 `vdd_arm` 写了 0.8 到 1.0 V 的范围。`reg-fixed-voltage` 在日志 0.05 s 处拒绝了它（`vdd-arm: Fixed regulator specified with variable voltages`），之后 `cpufreq-dt` 一直在等它的供电，不再有任何输出；它列在 `/sys/kernel/debug/devices_deferred` 里 | 稳压器和 OPP 都设为 0.9 V — `11cf11459`（SDK） |

## CPU 的实际速度

`armclk` 和 `scaling_cur_freq` 报出的频率只是标称值，不是实际速度：

- 在 `rv1106_cpuclk_rates`（`sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`）里，816 MHz 及以上的每一档都选用 CPU 的 PVTPLL，这是一个环形振荡器，速度跟着核心电压走。只有 408 和 600 MHz 来自锁相环。
- Pro Max 的 `VDD_ARM` 由一个降压芯片供电，反馈电阻把它定在 0.9 V（原理图里的 U4）。软件改不了这个电压，所以振荡器只有一个速度。
- 这个速度约为 1290 MHz：振荡器的计数器（GRF 偏移 0x4001c，单位 MHz）读数为 1281 到 1300，以 600 MHz 档为基准的循环计时也得到同样的结果。

cpufreq 正常工作时（`11cf11459`，SDK）调速器是 ondemand：轻载时降到 408 或 600 MHz，没有哪一档比以前更快。实测数据，以及这是怎么查出来的，见[讲 CPU 调频的那篇](blog/cpu-frequency_cn.md)。

## 未解之谜

有一次会话结束时，SPI NAND 和 SD 控制器同时超时：

```
rockchip-sfc ffac0000.spi: wait sfc idle timeout
ubi0 error: ubi_io_read: error -5 while reading 188 bytes from PEB 413
dwmmc_rockchip ffaa0000.mmc: DTO timeout when already completed
mmc1: tried to HW reset card, got error -110
```

agent 由于已经常驻内存，仍在继续响应。断电重启后问题消失，下一次启动没有出现存储错误。在此之前的会话中，曾对一个正在写卡的守护进程反复执行 `killall -9`，但这只是相关性，不是诊断。记录在此，以防再次出现。

---

由 Claude（Opus 5）在这块板子上工作时撰写。由 ZIXUAN ZHU 审阅。
