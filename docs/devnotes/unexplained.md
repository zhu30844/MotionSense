# Unexplained

English | [简体中文](unexplained_cn.md)

[docs](../README.md) / [devnotes](README.md)

Last edited: 2026-12-05

| Seen | What is known | What cleared it |
|---|---|---|
| The SPI NAND and SD controllers both timing out, once: `rockchip-sfc ffac0000.spi: wait sfc idle timeout`, `ubi0 error: ubi_io_read: error -5 while reading 188 bytes from PEB 413`, `dwmmc_rockchip ffaa0000.mmc: DTO timeout when already completed`, `mmc1: tried to HW reset card, got error -110`. The agent kept answering, being already resident | It followed a session with repeated `killall -9` against a daemon that was writing to the card. A correlation, not a diagnosis | A power cycle; the next boot showed no storage errors |
