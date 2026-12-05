# The SD card

English | [简体中文](sd-card_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-05

**The filesystem must not use `orphan_file`.** e2fsprogs 1.47 and later enable
it by default. It occupies ext4 ro_compat bit 16, which this 5.10 kernel does
not support, so the card mounts read-only and the auto-mount rule — which asks
for read-write — fails. `/mnt/sdcard` never appears and the daemon waits for
storage without recording. To clear it, on a PC:

```bash
sudo e2fsck -f /dev/sdX1
sudo tune2fs -O ^orphan_file /dev/sdX1
```

**The card may need a retry to enumerate.** On this board it does not always
answer at the first probe frequency:

```
mmc_host mmc1: Bus speed (slot 0) = 400000Hz
mmc1: error -110 whilst initialising SD card
mmc_host mmc1: Bus speed (slot 0) = 300000Hz
mmc1: new high speed SDXC card at address 59b4
```

`rv1106g-motionsense-pro-max.dts` therefore omits the vendor's `non-removable`. With
that property set, the core scans once at probe, ignores the card-detect pin
and never retries, making a boot-time failure permanent; reseating the card
raises no event.

Bus speed is capped at SD High Speed, 50MHz — `no-1-8-v` rules out the UHS
modes, which need 1.8V signalling. Measured on a 119GiB SDXC card:

| | |
|---|---|
| sequential read | 22.1 MB/s |
| sequential write | 19.0 MB/s |
| 4K random read | 0.70 ms median |
| 4K synced write | 9.4 ms median, 15 ms p95, 32 ms worst |

Recording at a few Mbps uses a small fraction of the bandwidth. The
synced-write latency applies if the metadata database is committed with
`PRAGMA synchronous=FULL`.
