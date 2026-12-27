# 设备端布局

[English](device-layout.md) | 简体中文

[docs](../README_cn.md) / [design](README_cn.md)

最后编辑：2026-12-24

```
/oem/usr/bin/MotionSense                     the C daemon
/oem/usr/bin/motionsense-agent               the Go HTTP UI/API, port 80
/oem/usr/bin/ms-syslog                       copies the system log to storage
/oem/usr/bin/ms-update                       starts an update (see Updates)
/oem/usr/share/MotionSense/fonts/            OSD font
/oem/usr/lib/                                Rockchip media libraries
/etc/init.d/S99motionsense                   start script (installed by the app build)
/etc/init.d/S97ms-syslog                     starts the log copy independently
/etc/motionsense/board.json                  board file (from the board overlay)
/userdata/update/                            update package, its result and log
/mnt/sdcard/MotionSense/config.json          configuration
/mnt/sdcard/MotionSense/motionsense.log      stderr of the vendor libraries
/mnt/sdcard/MotionSense/agent.log            agent log
/mnt/sdcard/MotionSense/system.log           kernel, daemon and other system messages
/mnt/sdcard/MotionSense/system.log.1         previous system log
/mnt/sdcard/DCIM/                            recordings
```

字体按相对于二进制文件的位置（`../share/MotionSense/fonts/`）查找，不用绝对路径。

启动脚本就是应用自己的 `S99motionsense`，每块板子都相同。应用构建把它放在输出目录的 `root/` 下，`build.sh` 在盖 overlay 之前把它拷进 rootfs；overlay 里如果还带着一份，会把它替换掉。

## 系统日志

BusyBox 继续往内存里写日志。`ms-syslog` 每两秒检查一次 `/var/log/messages` 里有无新增内容。启动时如果还有较早的 `messages.0`，会先复制它，因此同一次开机期间重启这个服务可能会重复记录。运行中遇到 BusyBox 轮换日志，会先读完旧文件。录像进程无需等待日志复制。

服务按[板级文件](board-file_cn.md)选择存储，可移除的存储挂载后才开始写。日志追加到 `system.log`，每批写完调用 `fsync`，单个文件将超过 2 MiB 时轮换到 `system.log.1`。这两个文件可能含有网络和设备信息，创建权限为 0600。突然断电可能丢失最后一批日志。如果卡长时间缺失或不可写，部分日志可能在复制前就被 BusyBox 从内存里轮换掉。

## 启动过程

SDK 的 `S21appinit` 在开机时执行 `/oem/usr/bin/RkLunch.sh`，这个名字由各个应用用自己的启动逻辑来填。我们的这份通过调用厂商的 `insmod_ko.sh` 加载摄像头的内核模块，别的什么都不做。原先占着这个位置的是厂商的 `rkipc` 应用的脚本，它现在不再被构建：`project/app` 下的每个应用只在板级配置的 `RK_APP_TYPE` 里有它认识的名字时才构建，我们的名字是 `MOTIONSENSE`。这个变量留空会让所有应用都不构建，包括我们的。

`S99motionsense` 启动两个程序。两个程序各自等待存储，等多久都行：之后守护进程创建 `MotionSense/`，在没有配置时写出 `config.json`，并把 vendor 库的 stderr 接到 `motionsense.log`。SD 卡由 rootfs 中附带的 udev 规则（`sysdrv/tools/board/eudev/rules/61-sd-cards-auto-mount.rules`）自动挂载，支持 vfat/exfat/ntfs/ext2/3/4。

两个进程通过 `CFG_SOCKET_PATH`（`/tmp/motionsense-stream.sock`）通信，该 socket 由 C 守护进程创建，agent 连接它获取实时画面的 H264 帧。它只在 `config.h` 中定义一次；两端都读取这个名称。录制不经过它，因此 socket 故障只会损失实时画面，不影响其他功能。

守护进程只运行一个。它启动时在 `CFG_LOCK_PATH`（`/tmp/motionsense.lock`）上加锁，一直持有到退出，无论以什么方式退出；第二个副本会立刻以 `is already running` 结束，既不碰摄像头也不碰存储卡。`MotionSense --version` 打印版本，不启动任何东西；其他任何参数都会让它打印一行用法后结束。服务停止期间手动启动的副本同样持有这把锁：这时 `S99motionsense start` 会看到自己的守护进程连续五次立刻退出，然后重启板子，见 [supervision_cn.md](supervision_cn.md)。

正常启动的情况如下：

```
$ /etc/init.d/S99motionsense status
MotionSense: running
agent: running
$ grep sdcard /proc/mounts
/dev/mmcblk1p1 /mnt/sdcard ext4 rw,noatime 0 0
$ tail -1 /mnt/sdcard/MotionSense/agent.log
[stream] connected to /tmp/motionsense-stream.sock
$ ls /mnt/sdcard/DCIM/$(date +%F)/00001/
00000.ts  00001.ts  index.m3u8
```

## 库

二进制文件以 `RPATH=$ORIGIN/../lib` 链接，从 `/oem/usr/bin` 解析为 `/oem/usr/lib`。这覆盖了守护进程自身的 `NEEDED` 条目，但不覆盖传递依赖：`librockit.so` 需要 `librockchip_mpp.so.1` 和 `librga.so`，而解析某个库的依赖时不会参考可执行文件的 RPATH。因此 `S99motionsense` 导出 `LD_LIBRARY_PATH=/oem/usr/lib`。没有它，守护进程会在 exec 时以 `can't load library 'librockchip_mpp.so.1'` 退出。
