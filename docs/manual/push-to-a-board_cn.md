# 通过 adb 推送到运行中的开发板

[English](push-to-a-board.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-24

仓库根目录下的 `ms` 收纳了日常命令。不带参数运行会列出全部：

```
./ms status     what is running, safe mode, boot count, storage, clock
./ms logs       follow the system log, the agent's and the vendor libraries'
./ms deploy     build both programs and the web pages, push them, restart
./ms time       set the board's clock and RTC from this machine
./ms sim        the simulator and the web dev server together
```

在主机上或 devcontainer 里都能用：在主机上启动时，它会把自己转到容器里去执行。adb 只在容器里使用，因为板子归先启动的那个 adb 服务端所有，主机上的服务端会让容器里的看不到板子。如果找不到板子，在主机上执行 `adb kill-server`。

`ms deploy` 不推送任何库，因此设备上必须已有这些库。在改用 buildroot 提供的库之前构建的镜像中没有 `libsqlite3.so.0` 或 `libcjson.so.1`，守护进程将无法启动。在这类设备上烧录一次 `update.img`，之后 `ms deploy` 即可使用。

## 检查卡上的系统日志

镜像里的[系统日志复制服务](../design/device-layout_cn.md#系统日志)和录像进程各自启动。在 devcontainer 里用下面的命令检查 Pro Max 上的进程，并确认新消息写到了卡上。

```bash
adb shell '/etc/init.d/S97ms-syslog status'
adb shell 'logger -t ms-syslog-test "check card log"'
sleep 3
adb shell 'tail -n 20 /mnt/sdcard/MotionSense/system.log'
```

查较早的记录时，如果有 `system.log.1`，先读它。日志程序和启动脚本分别随 oem 和 rootfs 镜像安装，`ms deploy` 不改动它们。没有板子也可以在 devcontainer 里运行 `scripts/test-ms-syslog.sh`，检查日志轮换和缺少存储时的行为。

## 用 init 脚本停止服务

使用 `/etc/init.d/S99motionsense stop`，而不是 `killall -9`。

`SIGKILL` 不给守护进程释放 ISP 或关闭文件的机会，而且 [connections_cn.md](connections_cn.md#杀掉守护进程后-adb-变为-offline) 里讲的每一次 adb 掉线之前都是它。有一次它还打断了一个正在写入的 `adb push`，在设备上留下一个损坏的二进制文件，启动即段错误——而那次 push 报告的是成功。

被杀掉的程序还会在几秒内被重新拉起，而守护进程被杀后看门狗仍在计时：新的进程如果没有在约 45 秒内接上喂狗，板子就会复位。见 [supervision_cn.md](../design/supervision_cn.md)。

## 用校验和验证推送

`adb push` 报告成功并不足够。

```bash
adb push project/app/out/bin/motionsense-agent /oem/usr/bin/motionsense-agent
adb shell 'sync; md5sum /oem/usr/bin/motionsense-agent'
md5sum project/app/out/bin/motionsense-agent
```

## 仅重新烧录应用

应用位于独立分区，因此迭代时无需完整重新烧录。做一个只含这个分区的升级包发过去，板子自己刷好再起来，`userdata` 保持原样：

```bash
scripts/mk-update.sh --only oem
curl -T MotionSense-dev-1234abc-luckfox-pico-pro-max-update.tar http://172.32.0.93/api/update
```

其余细节见 [update-a-board_cn.md](update-a-board_cn.md)。在一块 Pro Max 上实测：20 MB，上传 9 秒，从开始上传算起 48 秒后板子重新应答。

不要用 `./rkflash.sh oem`，也不要用这个脚本其他的单分区目标。2026-12-05 用 `oem` 试过：

- 照原样用，`adb reboot loader` 之后它打印 "parameter is invalid"，什么也没写：板子在 Maskrom 模式，而脚本不会先下载 loader。它的退出码仍然是 0。
- 先用 `upgrade_tool db output/image/download.bin` 把 loader 下载进去，写入会报告成功。下一次启动时内核既挂不上 `oem` 也挂不上 `userdata`，厂商的挂载脚本把两个都格式化，板子上没有了应用，于是反复重启。`./rkflash.sh update` 能把它救回来，但 `userdata` 里原来的东西没有了。

通过 adb 推送二进制文件并重启服务还要更快，`./ms deploy` 做的就是这件事。
