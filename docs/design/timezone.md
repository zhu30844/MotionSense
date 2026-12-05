# Timezone

English | [简体中文](timezone_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-05

The image carries no zoneinfo database, so a named zone does not resolve.
`overlay-motionsense/etc/TZ` holds a POSIX zone string, which uclibc reads
directly:

```
AWST-8
```

The sign is inverted from what the name suggests: `AWST-8` means UTC+8. It
reaches the image through `RK_POST_OVERLAY` like everything else in that
directory, so no separate step is needed at packaging time.

Without it the device runs on UTC, and both the OSD timestamp and the
recording start times — which call `localtime()` — are off by the offset.

The clock itself comes from the RTC at boot, and nothing corrects it
afterwards: the image has no ntpd. `./ms time` sets the clock and the RTC from
a PC. A cold start with a flat RTC battery records under whatever date the
clock holds.
