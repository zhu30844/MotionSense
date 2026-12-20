# 升级

[English](updates.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`UPD` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## UPD-1：用一个包升级

**定义。** 运行中的板子，通过 HTTP 发给它一个包就能升级。

**详细描述。** 包是一个普通的 tar：一份清单、校验和，以及最多四个镜像。它作为请求体发到 `PUT /api/update`。板子应答之后重启，由 recovery 系统把镜像写进去。

**笔记。** 写在 [updates_cn.md](../design/updates_cn.md)、[api_cn.md](../web/api_cn.md#接口)。

## UPD-2：升级不怕掉电

**定义。** 升级过程中任何时候掉电，板子都还能启动，并把升级做完。

**详细描述。** 让板子进 recovery 的那个标记最后才清，所以掉了电的刷写会从头再来。引导加载程序从来不写。recovery 自己是在运行中的系统里重写的，在设任何标记之前。

**笔记。** 写在 [updates_cn.md](../design/updates_cn.md)。试过在写根文件系统时拔电。没覆盖到的：新系统完整刷进去了却启动不了，这种情况要通过 USB 重新烧录。

## UPD-3：不对的包被拒绝

**定义。** 给别的板子的包、损坏的包、带着不许写的部分的包，在擦除任何东西之前就被拒绝。

**详细描述。** 一个包要检查两次：重启之前由运行中的系统查，擦除之前由 recovery 再查。被拒绝的包会删掉，原因返回给发送的人。

**笔记。** 写在 [updates_cn.md](../design/updates_cn.md)。包没有签名。

## UPD-4：看得到版本

**定义。** 板子说明自己运行的是哪个版本，这样能看出升级有没有成功。

**详细描述。** 它在 `/api/status` 里，也在状态页上。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#升级)、[updates_cn.md](../design/updates_cn.md)。

## UPD-5：为升级准备的分区表

**定义。** 升级需要的分区表在 2.0 发布之前就位，以后的版本不会为了它要求重新烧录。

**详细描述。** 它有 `misc`、`recovery`，以及一个放得下最大可能的升级包的 `userdata`。

**笔记。** 写在 [partitions_cn.md](../design/partitions_cn.md)、[milestones_cn.md](../roadmap/milestones_cn.md#升级)。

## UPD-6：不登录不能升级

**定义。** 不登录就不能升级板子。

**详细描述。** 暂无。

**笔记。** 写在 [milestones_cn.md](../roadmap/milestones_cn.md#升级)、[updates_cn.md](../design/updates_cn.md)。现在任何能连到 agent 的人都能刷这块板子。它靠的是 BE-8。
