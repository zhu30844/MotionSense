# 未解之谜

[English](unexplained.md) | 简体中文

[docs](../README_cn.md) / [devnotes](README_cn.md)

最后编辑：2026-12-05

| 现象 | 已知的情况 | 怎么消失的 |
|---|---|---|
| SPI NAND 和 SD 控制器同时超时，出现过一次：`rockchip-sfc ffac0000.spi: wait sfc idle timeout`、`ubi0 error: ubi_io_read: error -5 while reading 188 bytes from PEB 413`、`dwmmc_rockchip ffaa0000.mmc: DTO timeout when already completed`、`mmc1: tried to HW reset card, got error -110`。agent 由于已经常驻内存，仍在继续响应 | 在此之前的会话中，曾对一个正在写卡的守护进程反复执行 `killall -9`。这只是相关性，不是诊断 | 断电重启；下一次启动没有出现存储错误 |
