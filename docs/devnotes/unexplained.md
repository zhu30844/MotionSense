# Unexplained

English | [简体中文](unexplained_cn.md)

[docs](../README.md) / [devnotes](README.md)

Last edited: 2026-12-24

| Seen | What is known | What cleared it |
|---|---|---|
| Live view went black while the OSD clock kept ticking. The SD card also held a black interval spanning at least 3 min 41 s | Decoded four consecutive TS files at 1920×1080. Outside the 480×72 region around the OSD at the bottom right, every luma sample was zero for 226 consecutive frames. The OSD gave the elapsed time. The daemon feeds the watchdog when the stored frame count advances, even with black frames | The picture returned in the next recording session. A few black frames recurred in later sessions. The kernel log from the long blackout was gone and the cause is unknown |
| The SPI NAND and SD controllers both timing out, once: `rockchip-sfc ffac0000.spi: wait sfc idle timeout`, `ubi0 error: ubi_io_read: error -5 while reading 188 bytes from PEB 413`, `dwmmc_rockchip ffaa0000.mmc: DTO timeout when already completed`, `mmc1: tried to HW reset card, got error -110`. The agent kept answering, being already resident | It followed a session with repeated `killall -9` against a daemon that was writing to the card. A correlation, not a diagnosis | A power cycle; the next boot showed no storage errors |
