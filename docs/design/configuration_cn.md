# 配置

[English](configuration.md) | 简体中文

[docs](../README_cn.md) / [design](README_cn.md)

最后编辑：2026-12-05

存储上 `MotionSense/` 目录里的 `config.json` 存放用户可以改的内容。文件不存在时守护进程按默认值写出一份，启动时读取一次。缺失的键取默认值。类型不对的值会被忽略，并在日志里留一条警告；文件不是合法 JSON 时保持原样不动，使用默认值。

| 键 | 默认值 | 含义 |
|---|---|---|
| `record.width`、`record.height` | 1920、1080 | 录制分辨率 |
| `record.fps` | 30 | 录制流的传感器帧率 |
| `record.bitrate_kbps` | 4000 | |
| `record.gop` | 60 | 关键帧间隔，单位为帧 |
| `live.width`、`live.height` | 1920、1080 | 实时画面分辨率 |
| `live.fps` | 30 | 与 `record.fps` 相等时保留传感器给出的每一帧；设为一半则隔一帧取一帧 |
| `live.bitrate_kbps` | 2000 | |
| `live.gop` | 30 | 关键帧间隔，单位为帧；新观看者要等到一个关键帧 |
| `ivs.width`、`ivs.height` | 640、360 | 运动检测所用的分辨率 |
| `ivs.fps` | 15 | |
| `ivs.md_interval` | 4 | 每 N 帧分析一次 |
| `ivs.md_sensibility` | 3 | 检测灵敏度，1 到 5 |
| `ivs.md_night_mode` | true | |
| `ivs.thresh_sad`、`ivs.thresh_move` | 40、2 | 检测阈值 |
| `ivs.area_ratio` | 0.05 | 画面中有多大比例在动才算运动 |
| `ivs.poll_ms` | 100 | 轮询检测结果的间隔 |
| `ivs.fps_low`、`ivs.fps_high` | 1、30 | 无运动和有运动时的录制帧率 |
| `ivs.motion_debounce_ms` | 1000 | 运动日志的采样间隔 |
| `osd.font_size`、`osd.margin` | 36、16 | 像素 |
| `osd.position` | `bottom-right` | `top-left`、`top-right`、`bottom-left` 或 `bottom-right` |
| `storage.hls_duration_s` | 0 | 0 表示每个关键帧切一个分段；大于 0 时还要求攒够这么多秒 |
| `storage.disk_free_min_mb` | 2048 | 剩余空间低于此值时删除最旧的日期 |
| `storage.cleanup_every_ts` | 20 | 每隔多少个分段检查一次剩余空间 |
