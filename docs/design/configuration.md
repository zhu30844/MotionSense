# Configuration

English | [简体中文](configuration_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-05

`config.json`, in `MotionSense/` on storage, holds what the user may change. The
daemon writes it with the defaults when there is none, and reads it once at
start. A missing key takes its default. A value of the wrong type is ignored
with a warning in the log; a file that is not valid JSON is left as it is and
the defaults are used.

| Key | Default | Meaning |
|---|---|---|
| `record.width`, `record.height` | 1920, 1080 | Recording resolution |
| `record.fps` | 30 | Sensor frame rate of the recording stream |
| `record.bitrate_kbps` | 4000 | |
| `record.gop` | 60 | Frames between keyframes |
| `live.width`, `live.height` | 1920, 1080 | Live view resolution |
| `live.fps` | 30 | Equal to `record.fps` keeps every frame the sensor gives; half of it keeps every other one |
| `live.bitrate_kbps` | 2000 | |
| `live.gop` | 30 | Frames between keyframes; a new viewer waits for one |
| `ivs.width`, `ivs.height` | 640, 360 | Resolution motion is detected at |
| `ivs.fps` | 15 | |
| `ivs.md_interval` | 4 | Analyse every N frames |
| `ivs.md_sensibility` | 3 | Detector sensitivity, 1 to 5 |
| `ivs.md_night_mode` | true | |
| `ivs.thresh_sad`, `ivs.thresh_move` | 40, 2 | Detector thresholds |
| `ivs.area_ratio` | 0.05 | Fraction of the frame that must move to count as motion |
| `ivs.poll_ms` | 100 | How often the detector is polled |
| `ivs.fps_low`, `ivs.fps_high` | 1, 30 | Recording frame rate without and with motion |
| `ivs.motion_debounce_ms` | 1000 | Sampling interval of the motion log |
| `osd.font_size`, `osd.margin` | 36, 16 | Pixels |
| `osd.position` | `bottom-right` | `top-left`, `top-right`, `bottom-left` or `bottom-right` |
| `storage.hls_duration_s` | 0 | 0 cuts a segment at every keyframe; above 0 also requires that many seconds |
| `storage.disk_free_min_mb` | 2048 | Old days are deleted below this much free space |
| `storage.cleanup_every_ts` | 20 | Segments between free-space checks |
