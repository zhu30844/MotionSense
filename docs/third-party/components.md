# Third-party components

English | [简体中文](components_cn.md)

[docs](../README.md) / [third-party](README.md)

Last edited: 2026-12-11

`LICENSE` (MIT), at the repository root, covers the code written for this
project, and `hardware/LICENSE` (CERN-OHL-P v2) the hardware designed for
it. This file says which paths each covers, and lists everything else in
the tree and the terms it carries. Paths are relative to the repository root, not to this directory.

## Covered by LICENSE (MIT)

| Path | |
|---|---|
| `src/`, `include/` | the C daemon |
| `agent/` | the Go agent and its web assets, except `agent/static/js/video-js-*/` |
| `cmake/`, `scripts/`, `buildroot/`, `Makefile`, `CMakeLists.txt` | build |
| `onboard/` | what is installed on the board as it is: scripts and their configuration |
| `ms`, `docs/` | the day-to-day commands, and docs |
| `hardware/promax-baseboard/bringup/` | the baseboard's self-test, a program |

## Covered by hardware/LICENSE (CERN-OHL-P v2)

The CERN Open Hardware Licence Version 2 - Permissive.

| Path | |
|---|---|
| `hardware/promax-baseboard/` | the baseboard: the schematic, the board, the scripts that generate them, the design record, the review, the test results and the guide. Not `bringup/`, above, and not what the next table lists under it |
| `hardware/enclosure/` | the enclosure, as the scripts that model and render it |

## Distributed here, under their own terms

| Path | Owner | License |
|---|---|---|
| `3rdparty/osd/*.c`, `*.h` | Rockchip Electronics Co., Ltd. | 3-clause BSD — `3rdparty/osd/LICENSE` |
| `3rdparty/osd/DejaVuSansMono.ttf` | Bitstream, Inc.; DejaVu and Arev authors | Bitstream Vera + Arev — `3rdparty/osd/DejaVuSansMono.LICENSE` |
| `agent/static/js/video-js-8.20.0/` | Brightcove / Video.js authors | Apache-2.0 |
| `vendor/pcsim/sample/` | Blender Foundation, www.bigbuckbunny.org | CC BY 3.0. Ten seconds of Big Buck Bunny, re-encoded by `gen.sh`. |
| `hardware/promax-baseboard/baseboard.pretty/`, `hardware/promax-baseboard/baseboard.3dshapes/` | The EasyEDA and LCSC part library | No licence is stated in the files. Footprints and 3D models fetched by LCSC part number with `easyeda2kicad`, as [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md) records; two footprints were changed by hand. Copies of the footprints are also inside `baseboard.kicad_pcb` |
| `hardware/promax-baseboard/guide-r0.1/font.json` | The X.Org misc-fixed fonts | Public domain, by the font's own notice. The glyphs of the 5x8 font, as numbers |

The OSD sources reference their license file from each header; that file is
`3rdparty/osd/LICENSE`.

The OSD font is DejaVu Sans Mono, replacing the font the SDK ships. The OSD
draws an ASCII timestamp only.

## Referenced, not distributed

| Path | Owner | How it gets there |
|---|---|---|
| `3rdparty/media-server/` | ireader | MIT. Submodule pinned at `ea53ac6`. `3rdparty/media-server-local/hls-media.c` is one file of it carrying a local fix, under the same terms. |
| `vendor/*/include/`, `vendor/*/lib/` | Rockchip Electronics Co., Ltd. | Not in this repository. Created by `scripts/sync-vendor.sh`, which extracts it from a Luckfox SDK checkout. |

## vendor/

`vendor/` holds Rockchip's prebuilt `librockit`, `librkaiq`, `librockchip_mpp`
and `librga` with 462 headers, carrying `Copyright (c) 2021 Fuzhou Rockchip
Electronics Co., Ltd`.

The headers state their own terms. `librockit` and the ISP headers open with
the SPDX line `GPL-2.0 WITH Linux-syscall-note OR Apache 2.0`; `librkaiq`,
`librockchip_mpp` and `librga` reproduce the Apache-2.0 notice in full. Either
branch permits redistribution in binary form, which is what makes a flashable
image built from this project distributable, provided the notices travel with
it.

The terms that apply are the ones shipped beside the binaries rather than
those of the public upstreams, because the SDK does not ship upstream builds:
the commit `media/mpp` records is not in `rockchip-linux/mpp`, and the one
`media/rga` records is not in `airockchip/librga`. Both are Rockchip-internal
builds whose licence travels in their headers.

It is needed only for standalone builds. The SDK app build reads the SDK's own
copies through `MS_RK_MEDIA_DIR`.

To populate it:

```bash
./scripts/sync-vendor.sh            # or: ./scripts/sync-vendor.sh <sdk-path>
```

The script reads `media/` in the SDK, where these ship as source, so a plain
SDK clone is enough and no SDK build is required.

## Disclaimer

This inventory records what the files themselves state. It is not legal advice.