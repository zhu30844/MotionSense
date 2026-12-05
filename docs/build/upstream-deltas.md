# Upstream deltas that cannot be moved

English | [简体中文](upstream-deltas_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-05

Product changes live in the directories listed in
[board-configuration.md](board-configuration.md). Nine vendor files carry edits
that cannot move there, because they are where build switches are read rather
than declared. These need merging by hand when syncing upstream:

| File | Why |
|---|---|
| `media/luckfox/Makefile` | reads `RK_ENABLE_LUCKFOX_TEST` |
| `media/sysutils/Makefile` | reads `RK_ENABLE_SYSUTILS_TESTS` |
| `media/ive/ive/CMakeLists.txt`, `media/rga/Makefile`, `media/rockit/rockit/mpi/CMakeLists.txt` | read `RK_ENABLE_SAMPLE` and friends |
| `media/cfg/cfg.mk` | `CONFIG_RK_ISP_BUILD_DEMO=n`, a value not a switch |
| `sysdrv/Makefile` | passes `BR2_CCACHE_DIR`; copies `*_defconfig` so a board can ship its own |
| `sysdrv/tools/board/buildroot/luckfox_pico_defconfig` | `BR2_DL_DIR` |
| `project/build.sh` | reads `LF_JOBS`, and `RK_RECOVERY_LUNCH_SCRIPT` for a board's own recovery script |

Turning a package **off** takes more than listing it. A `# BR2_X is not set`
line appended after the base defconfig is read as a comment and changes
nothing, so `gen-buildroot-defconfig.sh` deletes the enabling line from the
base instead.
