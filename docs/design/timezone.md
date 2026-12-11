# Timezone

English | [简体中文](timezone_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-11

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

A string with a rule for daylight saving, such as
`CET-1CEST,M3.5.0,M10.5.0/3`, is honoured by both programs. The daemon and
busybox get it from uclibc. Go reads the `TZ` variable and `/etc/localtime`
and knows nothing of `/etc/TZ`, so the agent reads the file itself, in
`agent/localtime.go`, and hands the string to Go's own time zone code as the
footer of a zone file with no transitions, which is where Go takes a rule
from. Checked on 2026-12-11 with that string and with
`AEST-10AEDT,M10.1.0,M4.1.0/3`, at the second before and the second of each
change: `date` on a Pro Max and the agent's tests give the same local time.
No board has been run in such a zone. A zone whose name is in angle
brackets, `<+08>-8`, the agent does not read, and it stays on UTC.

The clock itself comes from the RTC at boot, and nothing corrects it
afterwards: the image has no ntpd. `./ms time` sets the clock and the RTC from
a PC. A cold start with a flat RTC battery records under whatever date the
clock holds. What is to replace this once the baseboard's clock is used is in
[clocks.md](clocks.md).
