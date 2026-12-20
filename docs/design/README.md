# MotionSense designs

English | [简体中文](README_cn.md)

[docs](../README.md)

Last edited: 2026-12-20

Notes on the parts of MotionSense that were designed for it rather than
taken from elsewhere: what the problem was, what was chosen and why, and
where the design stops. Some are built and some are agreed and not built
yet; each note says which. A note is about one part. How the parts fit
together is in [`architecture/`](../architecture/README.md), and what they
are for is in [`requirements/`](../requirements/README.md).

## Index

| Document | What it holds |
|---|---|
| [On-device layout](device-layout.md) | Where everything is on a running board, and how it starts |
| [The board file](board-file.md) | The file in the image that states what the board has |
| [Configuration](configuration.md) | `config.json`: what the user may change, key by key |
| [Partitions](partitions.md) | The partition table, and what each partition is for |
| [Updates](updates.md) | How a running board is updated through the recovery system |
| [Modules in the agent](modules.md) | A state for every part the board may lack, two kinds of failure, and the fallback address on Ethernet: talked through, and not built yet |
| [Supervision](supervision.md) | Three layers against a recorder that has stopped, from a restart to the watchdog |
| [The Ethernet address](ethernet-address.md) | Where the address is kept, and how it is chosen |
| [The USB network's addresses](usb-network.md) | The two addresses of the USB network, and why they are fixed |
| [The SD card](sd-card.md) | What the card's filesystem must and must not have |
| [The clocks](clocks.md) | Which clock sets the time on a board with two, one or none to believe: agreed, and not built yet |
| [Timezone](timezone.md) | Local time without a zone database |
| [Events and the recording database](events.md) | Events as intervals: agreed, and not built yet |
| [Adaptive time-lapse PTS](adaptive-timelapse-pts.md) | One stream that is a time-lapse while the scene is still and real time while it moves |
