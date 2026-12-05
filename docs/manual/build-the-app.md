# Building only the app

English | [简体中文](build-the-app_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

```bash
cd project/app/motionsense
make            # both binaries, staged into project/app/out
make c-daemon   # C only
make go-agent   # Go only
make clean
make info       # prints the resolved toolchain / media / output paths
```

`go-agent` depends on `c-daemon` purely for ordering: `Makefile.param` sets
`MAKEFLAGS += -j`, and without the dependency the two race and
`MAROC_STRIP_DEBUG_SYMBOL` can catch a half-written agent binary.

Then `./build.sh firmware` from the SDK root to repack images.

## Standalone (no image, just the binary)

```bash
cd project/app/motionsense
cmake -S . -B build && cmake --build build -j
```

The toolchain is resolved in this order: an explicit `-DCMAKE_C_COMPILER`
(what the SDK build passes), then `$LF_TOOLCHAIN`, then
`../../../tools/linux/toolchain/...` relative to this tree's place inside the
SDK. It is no longer vendored here.

A standalone build also needs Rockchip's libraries under `vendor/`, which are not in the repository — see
*Rockchip libraries* in [build/dependencies.md](../build/dependencies.md#rockchip-libraries). Populate it once with:

```bash
./scripts/sync-vendor.sh            # or: ./scripts/sync-vendor.sh <sdk-path>
```

## What earlier builds leave behind

Two directories keep what earlier builds put in them, so a file an app no
longer installs is still packaged: `project/app/out`, where the apps install,
and `output/out/oem`, where the oem partition is put together. After changing
`RK_APP_TYPE`, or dropping a file from what is installed, run
`./build.sh clean app` and delete `output/out/oem` before building. Leaving
out the second kept rkipc's `RkLunch-stop.sh`, a font and two libraries in an
image built without rkipc. CI builds from an empty tree and is not affected.
