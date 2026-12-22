# 值得记住的 bug

[English](bugs.md) | 简体中文

[docs](../README_cn.md) / [devnotes](README_cn.md)

最后编辑：2026-12-22

| 现象 | 原因 | 修复 |
|---|---|---|
| GPIO、PWM 或 OLED 出错后仍可能显示通过，按住 STOP 会重复测试舵机 | 读取失败被当成按下，写入结果没检查，低电平直接触发重测 | 检查读写结果，松开再按才重测，退出时关闭 PWM。模拟 PWM 下分别发送 SIGINT、SIGTERM 和 SIGHUP，enable 都回到零 |
| ADC 读数为零时算出 −18 V，命令行仍返回成功 | 只接 USB 的判断包含所有负值 | −1 V 及以下判失败。命令行模式在零点两侧各留 1 V 余量，兼容 USB 供电 |
| 自检启动时报“/bin/sh is already running” | 没有指定 PID 文件，start-stop-daemon 匹配到了另一个 shell | 给 S98bringup 单独的 PID 文件。在 Pro Max 上用脚本副本模拟按住 STOP，成功在后台启动 VIN 测试并把结果追加到底板日志 |
| 构建在约 20 分钟后的 app 阶段失败，`output/image` 只生成了一半 | Go 通过运行 git 来写入 VCS 信息，当构建用户不是该检出目录的所有者时，git 会因 `safe.directory` 而失败 | `-buildvcs=false` — `70d750e` |
| `/mnt/sdcard` 始终不挂载，没有守护进程启动，也没有任何提示说明原因 | 卡上的 ext4 带有 `orphan_file`（e2fsprogs 1.47+）；5.10 内核无法以读写方式挂载它，而自动挂载规则要求读写 | `tune2fs -O ^orphan_file` — 见 [design/sd-card_cn.md](../design/sd-card_cn.md) |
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
| `armclk` 读数是 1104 或 1200 MHz，但 816、1104 和 1200 MHz 跑同一个循环用时相同 | 816 MHz 及以上，CPU 的时钟来自它的 PVTPLL，一个速度跟着核心电压走的环形振荡器，而这块板子把电压定在 0.9 V：不管设哪一档都是约 1290 MHz。只有 408 和 600 MHz 来自锁相环 | 不需要修；速度要测，不要读。[讲 CPU 调频的那篇](../blog/cpu-frequency_cn.md) |
| `./rkflash.sh oem` 显示 "Download image ok"，之后板子反复重启，`/oem` 和 `/userdata` 都是空的 | 这个脚本只有在手工把 loader 下载进去（`upgrade_tool db`）之后才写得了单个分区；不这样做它打印 "parameter is invalid"，退出码却是 0。写完之后内核两个分区都挂不上：`oem` 报 `ubi_compare_lebs: unsupported on-flash UBI format`，`userdata` 报 `the layout volume was not found`，而厂商的 `S20linkmount` 会把挂不上的分区格式化。`userdata` 为什么也受影响没有查 | 没有修。单个分区用升级包，整片 flash 用 `./rkflash.sh update`：见 [push-to-a-board_cn.md](../manual/push-to-a-board_cn.md#仅重新烧录应用) |
