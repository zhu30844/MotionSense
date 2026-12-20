# 谁能进来

[English](access.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`ACC` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。

## ACC-1：登录

**定义。** 登录把网络上的人挡在外面。

**详细描述。** 它不打算挡住能碰到板子的人：他们可以拔卡，也可以重新烧录。密码的哈希和会话放在板子上。忘了密码由 STO-5 解决。

**笔记。** 写在 [events_cn.md](../design/events_cn.md#东西放在哪)、[milestones_cn.md](../roadmap/milestones_cn.md#功能)、[README](../../README_cn.md#适用范围)。在那之前，任何能连到板子的人都能看，也能刷它；README 说只在自己掌控的网络里用。它靠的是 BE-8。
