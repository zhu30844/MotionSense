# 需求索引

[English](index.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-29

每一条需求：编号、标题、现在到哪一步。标题链接到 [details_cn.md](details_cn.md) 里它的那一行，那里有它的定义、详细描述和笔记。这份清单是 2026-12-20 从其他文档已经写下的内容里整理出来的，之后由仓库主人补充；没有为它在板子上试过任何东西。给谁用、哪些不要求，也在那份文档里。

## 怎么读

编号不会重用，需求被去掉之后也一样。新需求取它那一组的下一个编号。

| 状态 | 含义 |
|---|---|
| 已实现 | 文档说它在 `main` 上已经做出来了 |
| 2.0 要有 | [2.0 里程碑](../roadmap/milestones_cn.md#20-里程碑)里还没勾的一项 |
| 2.0 之后 | 列在 [2.0 之后](../roadmap/milestones_cn.md#20-之后) |
| 已商定 | 定了还没做，也没有里程碑 |
| 未定 | 想要，还没有定 |
| 重构中 | 属于网页界面，而网页界面正在为 2.0 重做。`main` 上的可能是旧的样子、新的样子，或者两个都有，在 2.0 发布之前都不保证能用 |

状态跟着 [milestones_cn.md](../roadmap/milestones_cn.md) 走：那边勾掉一项，这里对应的那一行在同一个 pull request 里改。

## 录像

| 编号 | 需求 | 状态 |
|---|---|---|
| REC-1 | [上电就录](details_cn.md#rec-1) | 已实现 |
| REC-2 | [一天是一段录像](details_cn.md#rec-2) | 已实现 |
| REC-3 | [静止时低帧率，运动时全帧率](details_cn.md#rec-3) | 已实现 |
| REC-4 | [一个动作完整录下来](details_cn.md#rec-4) | 2.0 要有 |
| REC-5 | [画面里的时间](details_cn.md#rec-5) | 已实现 |
| REC-6 | [活动存成事件](details_cn.md#rec-6) | 2.0 要有 |
| REC-7 | [掉电只丢一个分段](details_cn.md#rec-7) | 已实现 |
| REC-8 | [掉电时没结束的事件补上结尾](details_cn.md#rec-8) | 2.0 要有 |
| REC-9 | [卡满了也继续录](details_cn.md#rec-9) | 已实现 |
| REC-10 | [没有存储就什么都不写](details_cn.md#rec-10) | 已实现 |
| REC-11 | [设置在一个文件里](details_cn.md#rec-11) | 已实现 |
| REC-12 | [光线变化不触发](details_cn.md#rec-12) | 2.0 之后 |
| REC-13 | [检测到人](details_cn.md#rec-13) | 2.0 之后 |

## 网页界面

浏览器从板子上得到什么，分两组：前端是页面，后端是 agent 提供给页面的东西。路由和字段遵守的规则在 [api_cn.md](../web/api_cn.md) 里。

### 前端

| 编号 | 需求 | 状态 |
|---|---|---|
| FE-1 | [直播页面](details_cn.md#fe-1) | 重构中 |
| FE-2 | [日历](details_cn.md#fe-2) | 重构中 |
| FE-3 | [回放一天](details_cn.md#fe-3) | 重构中 |
| FE-4 | [状态页](details_cn.md#fe-4) | 重构中 |
| FE-5 | [一个 Vue 应用](details_cn.md#fe-5) | 重构中 |
| FE-6 | [日志页](details_cn.md#fe-6) | 重构中 |
| FE-7 | [升级页](details_cn.md#fe-7) | 重构中 |
| FE-8 | [设置页](details_cn.md#fe-8) | 重构中 |
| FE-9 | [在直播页面上操作云台](details_cn.md#fe-9) | 重构中 |
| FE-10 | [时间轴上的温湿度](details_cn.md#fe-10) | 重构中 |

### 后端

| 编号 | 需求 | 状态 |
|---|---|---|
| BE-1 | [实时画面，给四个观看者](details_cn.md#be-1) | 重构中 |
| BE-2 | [板子的状态](details_cn.md#be-2) | 重构中 |
| BE-3 | [哪些天有录像，一天里有什么](details_cn.md#be-3) | 重构中 |
| BE-4 | [三类地址](details_cn.md#be-4) | 重构中 |
| BE-5 | [字段的规则](details_cn.md#be-5) | 重构中 |
| BE-6 | [通过接口读写设置](details_cn.md#be-6) | 重构中 |
| BE-7 | [云台控制与上电后的位置恢复](details_cn.md#be-7) | 重构中 |
| BE-8 | [认证中间件](details_cn.md#be-8) | 重构中 |
| BE-9 | [记录温湿度](details_cn.md#be-9) | 重构中 |

## 存储

| 编号 | 需求 | 状态 |
|---|---|---|
| STO-1 | [存储在镜像说的位置](details_cn.md#sto-1) | 已实现 |
| STO-2 | [一张 ext4 卡就够](details_cn.md#sto-2) | 已实现 |
| STO-3 | [别的版本的目录树放到一边](details_cn.md#sto-3) | 2.0 要有 |
| STO-4 | [卡上没有秘密](details_cn.md#sto-4) | 2.0 要有 |
| STO-5 | [长按按键恢复出厂](details_cn.md#sto-5) | 2.0 要有 |
| STO-6 | [卡在电脑上能播](details_cn.md#sto-6) | 已实现 |

## 无人值守

| 编号 | 需求 | 状态 |
|---|---|---|
| RUN-1 | [退出的程序重新启动](details_cn.md#run-1) | 已实现 |
| RUN-2 | [录像卡住就复位](details_cn.md#run-2) | 已实现 |
| RUN-3 | [只有录像能复位板子](details_cn.md#run-3) | 已实现 |
| RUN-4 | [一直失败的板子保持能连上](details_cn.md#run-4) | 已实现 |
| RUN-5 | [录像和网页各坏各的](details_cn.md#run-5) | 已实现 |
| RUN-6 | [缺了部件不拖住其余部分](details_cn.md#run-6) | 2.0 要有 |
| RUN-7 | [安全停止按钮](details_cn.md#run-7) | 2.0 要有 |

## 时间

| 编号 | 需求 | 状态 |
|---|---|---|
| TIME-1 | [本地时间](details_cn.md#time-1) | 已实现 |
| TIME-2 | [从电脑上对时](details_cn.md#time-2) | 已实现 |
| TIME-3 | [没有网络也保持时间](details_cn.md#time-3) | 2.0 要有 |
| TIME-4 | [不用电脑对时](details_cn.md#time-4) | 未定 |

## 网络

| 编号 | 需求 | 状态 |
|---|---|---|
| NET-1 | [以太网上用 DHCP 拿地址](details_cn.md#net-1) | 已实现 |
| NET-2 | [USB 线上是一块网卡](details_cn.md#net-2) | 已实现 |
| NET-3 | [硬件地址不变](details_cn.md#net-3) | 已实现 |
| NET-4 | [没人应答时用固定地址](details_cn.md#net-4) | 已商定 |
| NET-5 | [Wi-Fi](details_cn.md#net-5) | 2.0 之后 |
| NET-6 | [带序列号的主机名](details_cn.md#net-6) | 未定 |

## 升级

| 编号 | 需求 | 状态 |
|---|---|---|
| UPD-1 | [用一个包升级](details_cn.md#upd-1) | 已实现 |
| UPD-2 | [升级不怕掉电](details_cn.md#upd-2) | 已实现 |
| UPD-3 | [不对的包被拒绝](details_cn.md#upd-3) | 已实现 |
| UPD-4 | [看得到版本](details_cn.md#upd-4) | 已实现 |
| UPD-5 | [为升级准备的分区表](details_cn.md#upd-5) | 已实现 |
| UPD-6 | [不登录不能升级](details_cn.md#upd-6) | 2.0 要有 |

## 谁能进来

| 编号 | 需求 | 状态 |
|---|---|---|
| ACC-1 | [登录](details_cn.md#acc-1) | 2.0 之后 |

## 运行在什么上

| 编号 | 需求 | 状态 |
|---|---|---|
| PLAT-1 | [Pro Max](details_cn.md#plat-1) | 已实现 |
| PLAT-2 | [带不带底板同一个镜像](details_cn.md#plat-2) | 已实现 |
| PLAT-3 | [板级文件](details_cn.md#plat-3) | 已实现 |
| PLAT-4 | [底板上的东西都用上](details_cn.md#plat-4) | 2.0 要有 |
| PLAT-5 | [Pico Ultra](details_cn.md#plat-5) | 2.0 之后 |
| PLAT-7 | [屏幕、麦克风和扬声器](details_cn.md#plat-7) | 2.0 之后 |

## 开发它

| 编号 | 需求 | 状态 |
|---|---|---|
| DEV-1 | [没有板子也能做页面](details_cn.md#dev-1) | 已实现 |
| DEV-2 | [镜像在 Linux 上构建](details_cn.md#dev-2) | 已实现 |
