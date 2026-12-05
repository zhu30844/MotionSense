# 升级运行中的板子

[English](update-a-board.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

运行中的板子用一个文件来升级，就是升级包：打出来，送过去，板子自己重启并刷写。为什么这样设计、里面发生了什么，见 [updates_cn.md](../design/updates_cn.md)。

## 打包

在 SDK 里，`./build.sh` 跑完之后：

```bash
scripts/mk-update.sh                           # all four, for the board that was built
scripts/mk-update.sh --only "boot rootfs oem"  # without recovery
scripts/mk-update.sh --only oem                # the app alone
```

板名取自构建放进 rootfs 的那份 `board.json`，也就是板子拿来和升级包比对的那个文件；版本号取自 `scripts/version.sh`。要用别的值就给 `--slug` 和 `--version`。文件输出到 SDK 的 `output/release/`。

这个脚本在本仓库里，所以从 SDK 根目录执行时是 `project/app/motionsense/scripts/mk-update.sh`。

## 送过去

通过 agent，从任何能访问板子的机器上都行。走 USB 网络时板子是 `172.32.0.93`：

```bash
curl -T MotionSense-dev-1234abc-luckfox-pico-pro-max-update.tar http://172.32.0.93/api/update
```

`-T` 把文件作为 `PUT` 的请求体发出去。返回是 `202`，大约 2 s 后板子不再应答。

agent 不在、没法接收的时候，从 shell 来：

```bash
ssh root@172.32.0.93 'cat > /userdata/update/incoming.tar' < MotionSense-dev-1234abc-luckfox-pico-pro-max-update.tar
ssh root@172.32.0.93 /oem/usr/bin/ms-update /userdata/update/incoming.tar
```

`ms-update` 要写全路径，因为通过 ssh 执行的命令，`PATH` 里没有 `/oem/usr/bin`。它会打印 `package stored, the next boot flashes it`，然后重启板子。

## 确认结果

```bash
ssh root@172.32.0.93 cat /userdata/update/result         # ok: boot rootfs oem
ssh root@172.32.0.93 cat /userdata/update/recovery.log
curl -s http://172.32.0.93/api/status                    # "version" is the new one
```

结果只有一行：`ok:` 加上写了哪些分区，或者 `failed:` 加上原因。日志里每个分区一行，前面是 recovery 启动以来的秒数：

```
6.20 writing boot to /dev/mtd5
7.46 writing rootfs to /dev/mtd6
14.20 writing oem to /dev/mtd7
21.42 ok: boot rootfs oem
```

在 Pro Max 上走 USB 网络实测：

| 升级包 | 大小 | 上传 | 上传返回后多久重新应答 |
|---|---|---|---|
| `--only boot` | 3.6 MB | 2 s | 30 s |
| 四个都带 | 47 MB | 21 s | 63 s |

## 被拒绝的时候

被拒绝的升级包得到 `422`，原因就是返回的正文，板子上不会留下任何东西：

```
ms-update: package is for some-other-board, this board is luckfox-pico-pro-max
ms-update: not an update package: no manifest
```

其他的拒绝原因，以及都检查些什么，见 [updates_cn.md](../design/updates_cn.md)。

## 之后

- **ssh 会拒绝连接板子**，如果升级包里带了 `rootfs`：板子给自己生成了新的主机密钥。`ssh-keygen -R 172.32.0.93` 可以把旧的忘掉。
- **`/userdata` 里的东西还在。** 升级包从不写这个分区。
- **刷写中途断电不算失败。** 板子下次启动会从头再刷；怎么做到的见 [updates_cn.md](../design/updates_cn.md)。

为这一篇实际跑过的，在 Pro Max 上：四个都带的包和 `--only boot` 的包，两种送法，两种拒绝，以及各项确认。没有为这一篇跑的：另外两种 `--only` 写法；`ms-update --no-reboot`，它的用法提示里有这个选项；另一个升级正在进行时上传会得到的 `409`；断电，这一项在升级功能做出来的时候试过。
