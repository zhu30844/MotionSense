# Building and flashing an image

English | [简体中文](build-and-flash_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

```bash
git clone --recurse-submodules git@github.com:zhu30844/luckfox-pico-sdk.git
cd luckfox-pico-sdk
printf '9\n15\n' | ./build.sh lunch     # hardware "custom" -> MotionSense
./build.sh                              # ~20 min cold, minutes warm

adb reboot loader                       # put the board in maskrom/loader mode
./rkflash.sh update
```

`upgrade_tool` segfaults on some hosts and runs correctly inside the
devcontainer, so flash from there if `./rkflash.sh` dies. It also segfaults
when it cannot open the board: in Maskrom mode the USB node is `root:root`
0664 unless the host has a udev rule, which is why `dev` in the devcontainer
is in group `root`.

`update` is the working path. Do not use `rkflash.sh`'s single-partition
targets (`boot`, `rootfs`, `oem`, ...): as they are they fail with "parameter
is invalid", and made to work they cost the board what is on it. See
[*Reflashing just the app*](push-to-a-board.md#reflashing-just-the-app).

The image is `output/image/update.img`, with a timestamped copy under
`IMAGE/IPC_SPI_NAND_BUILDROOT_RV1106_MOTIONSENSE_<date>_RELEASE_TEST/`.

Submodules nest two deep — this app under the SDK, and media-server under this
app — so `--recurse-submodules` is not optional. On an existing checkout:
`git submodule update --init --recursive`.

The SDK fork has a devcontainer with all of this set up; see *Development
container* in the [README](../../README.md#development-container).

The board config is not in `./build.sh lunch`'s numbered menu — that list is
hardcoded in `build.sh`. Pick it through the last entry, `custom`, which lists
everything matching `BoardConfig_*/BoardConfig*.mk`. The index (15 above) will
shift if board configs are added or removed.
