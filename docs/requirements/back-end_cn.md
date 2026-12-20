# 后端

[English](back-end.md) | 简体中文

[docs](../README_cn.md) / [requirements](README_cn.md)

最后编辑：2026-12-20

`BE` 这一组的需求。每条有四个部分：标题、定义、详细描述和笔记；某个部分没有可写的，就写“暂无”。每条现在到哪一步，见 [index_cn.md](index_cn.md)。后端是 agent 提供给页面的东西。它正在为 2.0 重做，所以这里每条需求都标为重构中。

## BE-1：实时画面，给四个观看者

**定义。** 实时画面最多同时提供给四个观看者。

**详细描述。** 观看者只需一次交换就开始：浏览器的 offer 发到 `POST /api/stream`，回来的 answer 里已经带着板子能被连到的每个地址。之后画面从 agent 走 UDP 到浏览器，不经过 HTTP 服务器。第五个观看者得到 503。不管录像当时是什么帧率，实时画面永远是实时的。

**笔记。** 写在 [api_cn.md](../web/api_cn.md#接口)、[adaptive-timelapse-pts_cn.md](../design/adaptive-timelapse-pts_cn.md#时间轴模型)。

## BE-2：板子的状态

**定义。** 板子报告自己的状态：版本、运行时间、内存、处理器占用、温度，以及最后一个有录像的日子。

**详细描述。** 接口是 `GET /api/status`。板子说不出来的值是 `null`。不给负载均值：一块什么都没干的板子上它也在 10 左右。

**笔记。** 写在 [api_cn.md](../web/api_cn.md#字段)、[api_cn.md](../web/api_cn.md#不显示的)。除了这些，还在发一套旧的、排好格式的字段，给手写页面用：见 BE-5。

## BE-3：哪些天有录像，一天里有什么

**定义。** 板子说明哪些天有录像，以及某一天的分段和活动在哪里。

**详细描述。** 接口是 `GET /api/recordings/calendar` 和 `GET /api/recordings/{date}`。录像本身是 `/media/` 下的文件。在 Pro Max 上用现在的数据库量过：日历 8 ms，带 3,400 个标记的一整天约 135 ms。

**笔记。** 写在 [api_cn.md](../web/api_cn.md#路径)、[events_cn.md](../design/events_cn.md#汇总)。

## BE-4：三类地址

**定义。** 页面、接口和录像是三类地址，互相不会撞。

**详细描述。** `/api/` 下是接口，`/media/` 下是录像，其余的都是页面。

**笔记。** 写在 [api_cn.md](../web/api_cn.md#三个命名空间)。

## BE-5：字段的规则

**定义。** 每个接口的字段都遵守同一套规则。

**详细描述。** 名字用 camelCase。值是原始值，单位写在名字里。日期是 `YYYY-MM-DD`，时间是 RFC 3339。板子说不出来的值是 `null`。

**笔记。** 写在 [api_cn.md](../web/api_cn.md#字段)、[milestones_cn.md](../roadmap/milestones_cn.md#前端)。现在还有三处不遵守：`/api/status` 里排好格式的字段，录像开始时间只给了钟点，日历里的 `state` 是个数字。

## BE-6：通过接口读写设置

**定义。** 设置通过一个接口读取和替换。

**详细描述。** `GET /api/config` 读取，`PUT /api/config` 替换。

**笔记。** 写在 [api_cn.md](../web/api_cn.md#接口)。现在还没有。有了它，agent 就成了设置的写入者，而设置要放到板子上：见 STO-4。

## BE-7：转动云台的接口

**定义。** 云台通过一个接口来转动。

**详细描述。** 舵机用 PWM 驱动，每次转完就停发脉冲，这样舵机静止时不抖。所属模块失效的舵机不给脉冲。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[DESIGN-r0.1_cn.md](../../hardware/promax-baseboard/DESIGN-r0.1_cn.md)、[modules_cn.md](../design/modules_cn.md#两类故障)。现在还没有。舵机的代码在 `agent/internal/peripheral` 里，还没有东西用它。FE-9 调用的就是这个接口。

## BE-8：认证中间件

**定义。** 请求在到达路由之前先经过认证中间件。

**详细描述。** 暂无。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)。现在还没有。它守哪些路由、用户怎么登录，还没有设计。UPD-6 和 ACC-1 靠的就是它。

## BE-9：记录温湿度

**定义。** 记录温度和湿度，并提供给页面。

**详细描述。** agent 读底板上的传感器，一颗 SHT40，把读数存在卡上。没能读到的那一次在记录里就是缺的：不补任何值。

**笔记。** 写在 [decisions_cn.md](../roadmap/decisions_cn.md#已经定的)、[milestones_cn.md](../roadmap/milestones_cn.md#底板)、[modules_cn.md](../design/modules_cn.md#两类故障)。还没做。FE-10 显示这些读数。
