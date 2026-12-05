# The board file

English | [简体中文](board-file_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-05

`/etc/motionsense/board.json` states what the board has. Both programs read
it; `MS_BOARD_FILE` names another file, which is how `scripts/pcsim.sh` runs
them on a PC.

```json
{
  "name": "luckfox-pico-pro-max",
  "storage": {
    "root": "/mnt/sdcard",
    "removable": true
  }
}
```

| Key | Meaning | When missing |
|---|---|---|
| `name` | Which board this is. An update package must name the same one. | no package is accepted |
| `storage.root` | Where recordings, configuration and logs go. `DCIM/` and `MotionSense/` are created under it. | `/mnt/sdcard` |
| `storage.removable` | The root is a mount point that may be absent. Nothing is written until it is mounted. | `true` |

A missing file is the same as an empty one. The file belongs to the image, in
the board's `overlay-motionsense`, not to the app: the app is the same on
every board.
