# 升级

[English](updates.md) | 简体中文

最后编辑：2026-12-05

运行中的板子用升级包升级，由 recovery 小系统刷写。不能回到旧版本：新版本可能已经改了数据库，退回去就得让旧版本读得懂它。旧系统唯一的用处是把断电中断的升级刷完，而 recovery 用每个分区一份就能做到。

升级包是一个普通的 tar，由 `scripts/mk-update.sh` 从完成的构建里打出（`scripts/mk-release.sh` 会在发布包旁边打一个）：

| 成员 | 内容 |
|---|---|
| `manifest` | `board=` 和 `version=` 两行 |
| `SHA256SUMS` | 每个镜像一行 |
| `recovery.img`、`boot.img`、`rootfs.img`、`oem.img` | 默认四个都带，47 MB；`--only oem` 只打应用 |

```bash
scripts/mk-update.sh                           # all four, for the board that was built
scripts/mk-update.sh --only "boot rootfs oem"  # without recovery
scripts/mk-update.sh --only oem                # the app alone
```

板名取自构建放进 rootfs 的那份 `board.json`，也就是板子拿来和升级包比对的那个文件；版本号取自 `scripts/version.sh`。要用别的值就给 `--slug` 和 `--version`。文件输出到 SDK 的 `output/release/`。

永远不带 `uboot`：写它的时候断电，板子就完全起不来了。永远不带 `userdata`：配置和升级包本身都在里面。

升级包也带 `recovery.img`，除非用 `--only` 把它排除。recovery 不能重写自己，所以由 `ms-update` 在主系统里处理它，在设置任何标记之前：先读出分区的内容，只有和镜像不同才写入并回读校验。所以大多数升级不会动它。写入期间断电没有代价：板子照常启动。这种情况下会留下一个文件 `/userdata/update/recovery-pending`，只要它还在，不带 `recovery.img` 的升级包就会被拒绝：标记加上损坏的 recovery 会让板子无处可启动。任何带着它的升级包（每个发布包都带）都会把分区修好并继续升级。

一次升级的过程：

1. 用 `PUT /api/update` 上传升级包。agent 把它存成 `/userdata/update/incoming.tar`，然后运行 `ms-update`。
2. `update/ms-update` 检查板子有 `misc` 和 `recovery`、manifest 写的是这块板子（板级文件里的 `name`）、每个成员都是那四个镜像之一、校验和正确。然后把包移成 `update.tar`，把失败启动计数清零，在 `misc` 的 16 KB 偏移处写上 `boot-recovery`，板子重启。被它拒绝的包会被删掉，原因返回给调用方。
3. U-Boot 看到标记，启动 `recovery` 而不是 `boot`。
4. `update/recovery.sh` 在擦除任何东西之前再检查一遍升级包，然后逐个分区擦、写，镜像从 tar 里直接流出来。它在 `/userdata/update/result` 里留一行（`ok: boot rootfs oem` 或 `failed: ...`），旁边留一份日志，最后才清掉标记并重启。
5. `S99motionsense` 在开机时删掉 `/userdata/update` 里残留的升级包。

中途断电时标记还在，所以下次开机仍进 recovery，从头再刷一遍。写入失败会重试三次；断电不算一次。

LED 显示 recovery 进行到哪里：写入时快闪，成功后慢闪五秒，失败后长亮五秒。

agent 从不删除文件。删掉被拒绝或只传了一半的升级包是 `ms-update` 的事（后者用 `--discard`），开机清理是启动脚本的事。

recovery 脚本通过 `RK_RECOVERY_LUNCH_SCRIPT` 进入镜像，这是加在 `build.sh` 里的一个钩子：板级配置指定自己目录下的一个文件，这里是指向 `update/recovery.sh` 的符号链接。`RK_MISC` 设为 `blank-misc.img`，即空标记；不设置时默认是 `recovery-misc.img`，它会让第一次启动就进入 recovery 并带上 `--wipe_all`。

在板子上试过的：

- 通过接口完成一次完整升级；事先放在 `rootfs` 和 `oem` 里的文件升级后都没有了。
- 别的板子的包、带 `uboot.img` 的包、校验和不对的包、没有 manifest 的包都被拒绝，shell 和接口各试过。
- 接受之后才损坏的包：recovery 报告损坏，旧系统原样启动。
- 写 `rootfs` 时拔掉电源：恢复供电后从头重刷并完成。
- 带有改动过的 `recovery.img` 的升级包：分区回读的内容是新镜像，新的 recovery 随后刷入了其余分区。没有改动时分区原样不动。
- 擦掉 `recovery` 并留下 `recovery-pending`，相当于写它时断电：板子正常启动，拒绝了不带 `recovery.img` 的升级包，默认的升级包把它修好并完成了升级。

没有覆盖的：

- **任何能访问 agent 的人都能给板子刷固件。** 没有认证，升级包也没有签名。在 agent 有登录之前，这只适用于可信的网络。
- 写入失败和三次重试从来没有发生过：没有办法让好的 flash 写失败。
- 写进去的内容不回读，只检查升级包。
- 完整刷完却仍然起不来的新系统需要通过 USB 重刷。
- 只支持 NAND。Ultra 是 eMMC：它的分区表需要 `misc` 和 `recovery`，脚本需要一个写块设备的分支，它还需要自己的板级文件。现在它和 Pro Max 共用一份，连名字也是。
- 还没有页面。`/api/status` 里的 `version` 能看出升级是否成功；结果文件和日志是留给 adb 查看的。

这里写的是我们做出来的东西。通过 SDK 的 recovery 升级是怎么回事，对任何板子都适用的讲法，见[讲升级的那篇](../blog/recovery-updates_cn.md)。
