# Building and installing MotionSense

Last edited: 2026-12-04

MotionSense targets the Luckfox Pico Pro Max (Rockchip RV1106, SPI NAND).
It is built as an application inside the Luckfox SDK, and lives at
`project/app/motionsense` in a fork of that SDK:

- SDK fork: <https://github.com/zhu30844/luckfox-pico-sdk>
- This repo is a submodule of it.

Two things get built: `MotionSense`, the C daemon, and `motionsense-agent`,
the Go HTTP UI/API under `agent/`. Both land in `/oem/usr/bin` and are started
by the same init script.

---

## Quick start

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
is in group `root`. `rkflash.sh`'s
single-partition targets (`boot`, `rootfs`, ...) do not upload the loader
first and fail with "parameter is invalid"; `update` is the working path.

The image is `output/image/update.img`, with a timestamped copy under
`IMAGE/IPC_SPI_NAND_BUILDROOT_RV1106_MOTIONSENSE_<date>_RELEASE_TEST/`.

Submodules nest two deep — this app under the SDK, and media-server under this
app — so `--recurse-submodules` is not optional. On an existing checkout:
`git submodule update --init --recursive`.

A devcontainer is provided (`.devcontainer/` in the SDK fork) with the
toolchain, Go, and the `LF_*` environment variables already set. Building on
the host works too; `./build.sh` puts the cross toolchain on `PATH` itself.

---

## The build chain

`./build.sh` runs the SDK's normal pipeline. MotionSense enters it at the
app stage:

`./build.sh` runs `build_all` then `build_save`:

```
build_all
  ├─ build_sysdrv    u-boot, kernel, buildroot   -> output/out/{sysdrv_out,rootfs_uclibc_rv1106}
  ├─ build_media     Rockchip media libraries    -> output/out/media_out
  ├─ build_app       project/app/Makefile        -> output/out/app_out
  └─ build_firmware  staging, images, update.img -> output/image
build_save                                       -> IMAGE/<name>_<date>_RELEASE_TEST
```

Nothing in the SDK had to be edited to add the app: `project/app/Makefile`
discovers any subdirectory containing a `Makefile`.

```
build_app
  └─ $(wildcard ./*/Makefile) finds motionsense/Makefile
       ├─ c-daemon: cmake configure + build + install -> install-sdk/
       │            MAROC_COPY_PKG_TO_APP_OUTPUT      -> project/app/out/{bin,share}
       └─ go-agent: go build                          -> project/app/out/bin/
     project/app/out -> output/out/app_out
```

### build_firmware

This is where the partition images are assembled. The order matters, because
each step feeds the next:

```
build_env                    partition table + sys_bootargs   -> env.img
build_meta                   fastboot builds only             -> meta.img
__PACKAGE_ROOTFS             sysdrv rootfs tarball, then overlays
                             app_out/root, media_out/root, external/
                             + the generated /etc/init.d mount script
__PACKAGE_OEM                app_out and media_out {bin,lib,share,usr,etc}
                             -> oem staging, plus its init.d script
__RUN_PRE_BUILD_OEM_SCRIPT   RK_PRE_BUILD_OEM_SCRIPT
                             (preceded by __RUN_POST_CLEAN_FILES, which drops
                             the NPU/AIISP/audio models the board did not select)
build_mkimg <oem>            -> oem.img            (RK_BUILD_APP_TO_OEM_PARTITION=y)
__RUN_POST_BUILD_SCRIPT      RK_POST_BUILD_SCRIPT
post_overlay                 RK_POST_OVERLAY, rsync'd over the rootfs staging
build_mkimg <rootfs>         -> rootfs.img
__PACKAGE_USERDATA           media_out/install_to_userdata, app_out/install_to_userdata
__RUN_POST_BUILD_USERDATA_SCRIPT   reads RK_PRE_BUILD_USERDATA_SCRIPT
build_mkimg userdata         -> userdata.img
build_tftp_sd_update
build_updateimg              -> update.img
```

Four board-config hooks run in that sequence, all resolved relative to the
board config's own directory:

| Variable | When | This board |
|---|---|---|
| `RK_PRE_BUILD_OEM_SCRIPT` | after oem staging is populated, before `oem.img` | `motionsense-oem-pre.sh` |
| `RK_POST_BUILD_SCRIPT` | after `oem.img`, before overlays | `motionsense-rootfs-post.sh` |
| `RK_POST_OVERLAY` | after that, onto the rootfs staging | `overlay-motionsense` |
| `RK_PRE_BUILD_USERDATA_SCRIPT` | after userdata staging, before `userdata.img` | unset |

The oem hook is the place to strip files from the image: it runs against the
staging directory after everything has been copied in and before the
filesystem is made. `motionsense-oem-pre.sh` uses it to drop the demo and test
binaries the media build installs.

`motionsense-rootfs-post.sh` does the same for the rootfs staging, for what no
buildroot option leaves out: the compliance tools among libv4l's utilities and
`ssh-keyscan`, and the vendor's udev rule for its USB gadget with the helper it
runs. It also tells dhcpcd to leave `usb0` alone, since that interface has a
fixed address.

#### Who owns the files in the image

The build runs as an ordinary user, and the vendor's packing script counts on
fakeroot to make the files root's: it runs `chown -R 0:0` and then
`mkfs.ubifs` under fakeroot. The `mkfs.ubifs` in the SDK is statically linked,
which fakeroot cannot reach into, so every file in rootfs, oem and userdata
came out as the build user's, uid 1000 on the board, `/etc/shadow` and `/root`
included. The vendor's own `S50sshd` carries a `chown` of `/var/empty` for
that reason: sshd will not start otherwise.

The fix is a `mkfs.ubifs` that fakeroot can reach. `BR2_PACKAGE_HOST_MTD` in
`buildroot-packages.fragment` has buildroot build one for the build machine,
dynamically linked, and `mkfs_ubi.sh` uses it when it is there; then the
vendor's `chown` under fakeroot does what it was written to do, the top
directory of each partition included. Running the build with `sudo` is not
the way: Luckfox's own instructions warn against it, and it leaves root's
files all over the checkout. `mkfs.ubifs -U` was tried first: it makes every
file root's but not the directory the filesystem is built from.

Tried on a Pro Max: after flashing rootfs and oem, nothing on them belongs to
uid 1000, the top directories included, and sshd starts with buildroot's own
script. Not looked at: the ext4 images an eMMC board uses.

Note the vendor naming: the function is `__RUN_POST_BUILD_USERDATA_SCRIPT` but
the variable it reads is `RK_PRE_BUILD_USERDATA_SCRIPT`.

`build_mkimg` picks the filesystem from `RK_PARTITION_FS_TYPE_CFG` and the
size from `RK_PARTITION_CMD_IN_ENV`. For ubifs it calls
`sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh`, which builds three variants (2KB/128KB,
2KB/256KB, 4KB/256KB page/block) and symlinks the one matching the default
geometry to `<name>.img`.

### What Luckfox added on top of the Rockchip SDK

The hook and overlay machinery is Rockchip's; the scripts filling it are
Luckfox's, and they all live in `project/cfg/BoardConfig_IPC/`.

| Script | Hook | Used by |
|---|---|---|
| `luckfox-buildroot-oem-pre.sh` | `RK_PRE_BUILD_OEM_SCRIPT` | 11 board configs |
| `luckfox-buildroot-nocsi-oem-pre.sh` | same | 2 (boards with no camera) |
| `luckfox-glibc-oem-pre.sh` | same | none currently |
| `luckfox-userdata-pre.sh` | `RK_PRE_BUILD_USERDATA_SCRIPT` | 14 board configs |
| `luckfox-rv1106-tb-spi_nand-post.sh` | `RK_POST_BUILD_SCRIPT` | the SPI NAND fastboot config |
| `luckfox-rv1106-tb-emmc-post.sh` | same | the eMMC fastboot config |
| `luckfox-systemd-off-modem-post.sh` | same | none currently |

The `*-oem-pre.sh` scripts are all the same shape: an `lf_rm` helper and a
`remove_data()` that deletes from `$RK_PROJECT_PACKAGE_OEM_DIR` — the AIISP
models, `libdrm`, `libkms`, `libfreetype`, `libiconv`, `librkAVS`, `libjpeg`,
`libpng`, and the vqe data files. `motionsense-oem-pre.sh` is that file plus
this board's own removals.

`luckfox-userdata-pre.sh` deletes `*.sh` and `*.bmp` from the userdata staging.

The fastboot `*-post.sh` scripts are larger: they prune `usr/ko` down to the
modules a fast boot needs and strip the oem tree to a keep-list.

Overlays, same directory under `overlay/`:

| Overlay | Installs |
|---|---|
| `overlay-luckfox-config` | `usr/bin/luckfox-config` and two init scripts, `S99luckfoxconfigload` (runs `luckfox-config load` at boot) and `S99luckfoxcustomoverlay` |
| `overlay-luckfox-buildroot-init` | `S50sshd`, `S60micinit`, `S99hciinit`, `S99python`, `S99rtcinit`, `S99usb0config`, `etc/profile`, `usr/bin/iomux` |
| `overlay-luckfox-buildroot-shadow` | `etc/shadow`, `etc/ssh/sshd_config`, `etc/samba/{smb.conf,smbpasswd}` |
| `overlay-luckfox-wifibt-firmware` | rtl8723b firmware blobs |
| `overlay-luckfox-fastboot`, `-buildroot-tiny` | trimmed `etc/inittab`, `etc/fstab` for fast boot |
| `-buildroot-86panel`, `-rgb`, `-webbee`, `-sim7600g`, `-ppp`, `-glibc-*` | other Luckfox boards |

The Pro Max image takes none of them. `luckfox-config` re-muxes header pins at
boot, and the baseboard's pins are fixed in the device tree. Of the rest, most
did nothing in this image (no Python, `amixer`, `hciattach` or samba to act
on), and `S99rtcinit` would write 2024-01-01 into an RTC it found unset. What
was still needed is now MotionSense's own, installed by its `Makefile`:

| Was | Now |
|---|---|
| `S99usb0config` giving `usb0` `172.32.0.93` and bringing the gadget back after a replug | our own `S50usbdevice`, and `ms-net` |
| `chown` of `/var/empty` in `S50sshd` | not needed once the image's files are root's; `S50sshd` is buildroot's |
| `etc/ssh/sshd_config` with `PermitRootLogin yes` | `sshd_config` in this repository |
| `etc/shadow` with root's password | `BR2_TARGET_GENERIC_ROOT_PASSWD` in `buildroot-packages.fragment` |
| `etc/profile` | buildroot's |

The staging directory `output/out/rootfs_uclibc_rv1106` is not cleared by
`./build.sh firmware`, so a file from an overlay that has been dropped stays in
the image until `./build.sh rootfs` unpacks the directory afresh.

Luckfox also added to `build.sh` itself: the `LF_*` board-config variables
(`LF_TARGET_ROOTFS`, `LF_BOOT_MEDIA`, `LF_HARDWARE`, `LF_SYSTEM`,
`LF_ORIGIN_BOARD_CONFIG`, `LF_WIFI_SSID`/`LF_WIFI_PSK`,
`LF_ENABLE_SPI_NAND_FAST_BOOT`), the `lunch` menu built from those arrays, and
`lf_blkenvpackage`, which packs `sd_update.img` for SD-card boot mediums.

`Makefile` here is a thin wrapper. It includes `../Makefile.param` for the
cross toolchain and media paths, then drives the same CMake build the
standalone flow uses. Two details that bite if you copy it elsewhere:

- `CURRENT_DIR` must be evaluated *before* `include ../Makefile.param`, which
  pulls in `.BoardConfig.mk` and would otherwise be what
  `$(lastword $(MAKEFILE_LIST))` points at.
- `SHELL := /bin/bash` is required. `Makefile.param`'s copy and strip macros
  use `[[ ]]`, and GNU make does not pass `SHELL` down to sub-makes.

### Build parallelism

Buildroot serialises itself. Its Makefile declares `.NOTPARALLEL` unless every
package gets its own target and host directory, so without that the packages
build strictly one after another however many cores the host has, and the
board config turns the isolation on:

```
BR2_PER_PACKAGE_DIRECTORIES=y
```

Switching this changes the output layout, so buildroot has to be built from an
empty tree. `./build.sh clean rootfs` is not enough — it leaves
`output/{build,host,staging,target}` in place, and the first package then dies
in rsync with `mkdir .../per-package/<pkg>/target failed`. Delete
`sysdrv/source/buildroot/buildroot-2023.02.6/output` and its `.config` by hand
before the first build after the change. It is also experimental in
buildroot's own words: a package that silently relies on something it never
declared as a dependency builds today and fails under isolation.

The job count comes from `RK_JOBS`, three quarters of the host by default.
Override it with `LF_JOBS`, not `RK_JOBS` — `unset_env_config_rk` at the top
of `build.sh` blanks every `RK_*` it finds in the environment, so an `RK_JOBS`
from the caller is already gone by the time the default is applied:

```bash
LF_JOBS=$(nproc) ./build.sh rootfs
```

Raising it is not worth much. Measured on a 24-core host, rootfs from an empty
output directory with a warm ccache:

| jobs | wall |
|---|---|
| 12 | 148 s |
| 18 (the default) | 146 s |
| 24 | 144 s |
| 32 | 144 s |

Four seconds across the range. Load peaks around 7-13 and never approaches the
core count, because what limits this build is the dependency graph and the
serial parts of each package -- configure, install, the per-package rsync --
not the number of slots. Set `LF_JOBS` when you want to leave the machine
usable during a build, not to make the build faster.

`BR2_JLEVEL` is not the knob it looks like. Buildroot omits its own `-j` when
`MAKEFLAGS` already carries one, and `sysdrv/Makefile` always passes
`-j$(SYSDRV_JOBS)`, so package sub-makes take their parallelism from that
jobserver — `.NOTPARALLEL` only serialises the make that declares it, not
recursive ones. What `BR2_JLEVEL` still governs is a bare `make` run by hand
inside the buildroot tree, which is how a single package gets debugged; the
vendor base pinned it at 4 and the fragment sets it to 0 (one job per CPU
plus one).

### Building only this app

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

### Standalone (no image, just the binary)

```bash
cd project/app/motionsense
cmake -S . -B build && cmake --build build -j
```

The toolchain is resolved in this order: an explicit `-DCMAKE_C_COMPILER`
(what the SDK build passes), then `$LF_TOOLCHAIN`, then
`../../../tools/linux/toolchain/...` relative to this tree's place inside the
SDK. It is no longer vendored here.

A standalone build also needs Rockchip's libraries under `vendor/`, which are not in the repository — see
*Rockchip libraries* below. Populate it once with:

```bash
./scripts/sync-vendor.sh            # or: ./scripts/sync-vendor.sh <sdk-path>
```

### The Go agent

```
GOOS=linux GOARCH=arm GOARM=7 CGO_ENABLED=0 go build -trimpath -ldflags="-s -w"
```

No CGO is needed: `modernc.org/sqlite` is a pure-Go implementation, so the
binary is static and does not link against uclibc. `-s -w -trimpath` takes it
from 15.7MB to 11MB.

The Makefile builds the agent after `MAROC_STRIP_DEBUG_SYMBOL`, keeping the Go
binary out of that step; it runs GNU `strip`.

`-buildvcs=false` is required. Go otherwise runs git to stamp the commit into
the binary and fails the build where the user does not own the checkout, which
covers `docker run` as root and most CI:

```
fatal: detected dubious ownership in repository at '.../project/app/motionsense'
error obtaining VCS status: exit status 128
```

`agent/` has no `vendor/` directory, so a cold build downloads modules and
needs network access.

The agent listens on `:5000`, serves the web assets embedded via `go:embed`,
and reads frames from the C daemon over `/tmp/motionsense.sock`. It tolerates
starting before the C daemon: a missing database is logged and skipped, and
the socket reader retries.

### Pushing to a running board over adb

`ms`, at the top of this repository, holds the day-to-day commands. Run it
with no arguments for the list:

```
./ms status     what is running, safe mode, boot count, storage, clock
./ms logs       follow the system log, the agent's and the vendor libraries'
./ms deploy     build both programs and the web pages, push them, restart
./ms time       set the board's clock and RTC from this machine
./ms sim        the simulator and the web dev server together
```

It works from the host or from inside the devcontainer: started on the host,
it moves itself into the container. adb is only ever used from the container,
because the board belongs to whichever adb server started first, and a server
on the host would leave the container's unable to see it. If the board does
not show up, run `adb kill-server` on the host.

`ms deploy` pushes no libraries, so the device must already carry them.
Images built before the switch to buildroot-provided libraries have no
`libsqlite3.so.0` or `libcjson.so.1`, and the daemon will not start. Flash
`update.img` once on such a device, after which `ms deploy` works.

---

## Where dependencies come from

| Dependency | Source | Ships in |
|---|---|---|
| `librockit`, `librkaiq`, `librockchip_mpp`, `librga` | `output/out/media_out` (SDK build) | `/oem/usr/lib` |
| `libsqlite3`, `libcjson`, `libfreetype`, `libiconv` | buildroot sysroot | `/usr/lib` (rootfs) |
| `libhls`/`libmpeg` (`3rdparty/media-server`, submodule), `libosd` (`3rdparty/osd`) | built from source, static | linked in |

### Rockchip libraries

Selected by `MS_RK_MEDIA_DIR`: set — which the SDK `Makefile` does — the app
builds against `output/out/media_out`, tracking what the SDK just built. Unset,
it falls back to `vendor/`.

The Rockchip libraries under `vendor/` are not in the repository. `scripts/sync-vendor.sh` copies them in,
extracting the libraries and headers from an SDK checkout. It reads `media/`,
where the SDK ships them as source, so a plain SDK clone is enough and no SDK
build is required.

Only standalone builds need it. The SDK app build reads `output/out/media_out`.

The script copies the four `.so` files and their headers. It does not copy the
`.a` archives or `librockit_full/tiny.so`; nothing links them.

The distro libraries come from `cmake/SystemLibs.cmake`, which imports
them from the buildroot sysroot under the same CMake target names the
vendored copies used (`sqlite3::sqlite3`, `freetype::freetype`,
`iconv::iconv`), plus `cjson::cjson`.

### media-server

`3rdparty/media-server` is a submodule of ireader/media-server pinned at
`ea53ac6`, kept pristine. Only `libmpeg` and `libhls` are compiled; the rest of
that project (flv, mov, mkv, dash, rtsp, ...) is unused. The build glue is ours
and lives in `cmake/MediaServer.cmake`, because a submodule cannot carry local
files.

One file is not taken as-is. `hls_media_input()` asserts DTS continuity in a
way that does not allow `duration == 0` — "cut a segment on every keyframe",
which is what `storage.c` uses and what the default `hls_duration_s` of 0
selects. The patched copy lives in `3rdparty/media-server-local`
and `cmake/MediaServer.cmake` compiles it in place of the submodule's, so the
submodule never shows up dirty. See the README there for how to refresh it
after a version bump. Release builds define `NDEBUG` and compile the assert
out, so this only bites a `-DCMAKE_BUILD_TYPE=Debug` build, which aborts as
soon as recording starts.

When bumping the pin, match on the `libmpeg/source`, `libmpeg/include` and
`libhls/include` tree hashes rather than on a single file. Matching on
`hls-media.c` alone selects `8928fa5`, the newest upstream revision of a
rarely-touched file, where 20 of the other 48 files differ and the resulting
binary is 8KB smaller. At `ea53ac6`, 48 of the 49 compiled files are
byte-identical to the previously vendored copies.

Which buildroot packages this app needs is declared in
`buildroot-packages.fragment`, here in the app rather than in an SDK file
far from the code that needs it. The SDK passes `RK_BUILDROOT_DEFCONFIG`
straight to buildroot as a make target, so buildroot needs one complete
defconfig and has no fragment mechanism wired up; the fragment is applied
with:

```bash
./scripts/gen-buildroot-defconfig.sh
```

which regenerates `sysdrv/tools/board/buildroot/motionsense_defconfig` from
`luckfox_pico_defconfig` plus the declared packages, and refreshes the copy
inside the extracted buildroot tree. Run it after editing the fragment, then
rebuild. It is a separate step rather than a build hook because the defconfig
is consumed in the SDK's sysdrv stage, before any hook this app can register.

Two entries in the fragment are not packages. One names `busybox.fragment`,
which buildroot lays over the vendor's busybox configuration and which
switches telnet off, client and server (ssh is the way in), along with
`inetd`, `dnsd`, `crond`, `tftp` and `wget`, and switches `udhcpd` on for
`ms-net`. The other is root's
password, written as an MD5 hash: the toolchain's uClibc is built without
SHA-256 `crypt()`, so sshd refuses a password hashed the way buildroot hashes
one given in plain text. Removing something busybox installed needs buildroot
built from an empty `output`, for the reason given under per-package
directories above.

No shared library is packaged by this app. Everything it needs is already in
the image, so `install()` of the Rockchip `.so` files is skipped whenever
`MS_RK_MEDIA_DIR` is set.

---

## On-device layout

```
/oem/usr/bin/MotionSense                     the C daemon
/oem/usr/bin/motionsense-agent               the Go HTTP UI/API, port 5000
/oem/usr/bin/ms-update                       starts an update (see Updates)
/oem/usr/share/MotionSense/fonts/            OSD font
/oem/usr/lib/                                Rockchip media libraries
/etc/init.d/S99motionsense                   start script (installed by the app build)
/etc/motionsense/board.json                  board file (from the board overlay)
/userdata/update/                            update package, its result and log
/mnt/sdcard/MotionSense/config.json          configuration
/mnt/sdcard/MotionSense/motionsense.log      stderr of the vendor libraries
/mnt/sdcard/MotionSense/agent.log            agent log
/mnt/sdcard/DCIM/                            recordings
```

The font is found relative to the binary (`../share/MotionSense/fonts/`), not
by absolute path.

The start script is the app's own `S99motionsense`, the same on every board.
The app build puts it under `root/` of its output, which `build.sh` copies
into the rootfs before the overlays; an overlay that carried a copy would
replace it.

### The board file

`/etc/motionsense/board.json` states what the board has. Both programs read
it; `MS_BOARD_FILE` names another file, which is how `scripts/pcsim.sh` runs
them on a PC.

```json
{
  "name": "luckfox-pico-pro-max",
  "storage": {
    "root": "/mnt/sdcard",
    "removable": true
  }
}
```

| Key | Meaning | When missing |
|---|---|---|
| `name` | Which board this is. An update package must name the same one. | no package is accepted |
| `storage.root` | Where recordings, configuration and logs go. `DCIM/` and `MotionSense/` are created under it. | `/mnt/sdcard` |
| `storage.removable` | The root is a mount point that may be absent. Nothing is written until it is mounted. | `true` |

A missing file is the same as an empty one. The file belongs to the image, in
the board's `overlay-motionsense`, not to the app: the app is the same on
every board.

### Configuration

`config.json`, in `MotionSense/` on storage, holds what the user may change. The
daemon writes it with the defaults when there is none, and reads it once at
start. A missing key takes its default. A value of the wrong type is ignored
with a warning in the log; a file that is not valid JSON is left as it is and
the defaults are used.

| Key | Default | Meaning |
|---|---|---|
| `record.width`, `record.height` | 1920, 1080 | Recording resolution |
| `record.fps` | 30 | Sensor frame rate of the recording stream |
| `record.bitrate_kbps` | 4000 | |
| `record.gop` | 60 | Frames between keyframes |
| `live.width`, `live.height` | 1920, 1080 | Live view resolution |
| `live.fps` | 30 | Equal to `record.fps` keeps every frame the sensor gives; half of it keeps every other one |
| `live.bitrate_kbps` | 2000 | |
| `live.gop` | 30 | Frames between keyframes; a new viewer waits for one |
| `ivs.width`, `ivs.height` | 640, 360 | Resolution motion is detected at |
| `ivs.fps` | 15 | |
| `ivs.md_interval` | 4 | Analyse every N frames |
| `ivs.md_sensibility` | 3 | Detector sensitivity, 1 to 5 |
| `ivs.md_night_mode` | true | |
| `ivs.thresh_sad`, `ivs.thresh_move` | 40, 2 | Detector thresholds |
| `ivs.area_ratio` | 0.05 | Fraction of the frame that must move to count as motion |
| `ivs.poll_ms` | 100 | How often the detector is polled |
| `ivs.fps_low`, `ivs.fps_high` | 1, 30 | Recording frame rate without and with motion |
| `ivs.motion_debounce_ms` | 1000 | Sampling interval of the motion log |
| `osd.font_size`, `osd.margin` | 36, 16 | Pixels |
| `osd.position` | `bottom-right` | `top-left`, `top-right`, `bottom-left` or `bottom-right` |
| `storage.hls_duration_s` | 0 | 0 cuts a segment at every keyframe; above 0 also requires that many seconds |
| `storage.disk_free_min_mb` | 2048 | Old days are deleted below this much free space |
| `storage.cleanup_every_ts` | 20 | Segments between free-space checks |

The binary is linked with `RPATH=$ORIGIN/../lib`, resolving to `/oem/usr/lib`
from `/oem/usr/bin`. This covers the daemon's own `NEEDED` entries but not the
transitive ones: `librockit.so` needs `librockchip_mpp.so.1` and `librga.so`,
and resolving a library's dependencies does not consult the executable's
RPATH. `S99motionsense` therefore exports `LD_LIBRARY_PATH=/oem/usr/lib`.
Without it the daemon exits at exec with `can't load library
'librockchip_mpp.so.1'`.

### Timezone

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

The clock itself comes from the RTC at boot and from ntpd afterwards. A cold
start with a flat RTC battery records its first segment under whatever date
the clock held before ntpd corrects it.

The SDK's `S21appinit` runs `/oem/usr/bin/RkLunch.sh` at boot, a name each
app fills with its own start-up. Ours loads the camera's kernel modules by
calling the vendor's `insmod_ko.sh`, and nothing else. The vendor's `rkipc`
app, whose script used to be there, is not built: every app in `project/app`
builds only when `RK_APP_TYPE` in the board config holds a name it knows, and
ours is `MOTIONSENSE`. Left empty, that variable stops all apps being built,
this one included.

Two directories keep what earlier builds put in them, so a file an app no
longer installs is still packaged: `project/app/out`, where the apps install,
and `output/out/oem`, where the oem partition is put together. After changing
`RK_APP_TYPE`, or dropping a file from what is installed, run
`./build.sh clean app` and delete `output/out/oem` before building. Leaving
out the second kept rkipc's `RkLunch-stop.sh`, a font and two libraries in an
image built without rkipc. CI builds from an empty tree and is not affected.

`S99motionsense` starts the two programs. Each waits for storage itself, for as long as it takes: the
daemon then creates `MotionSense/`, writes `config.json` if there is none,
and sends the vendor libraries' stderr to `motionsense.log`. The SD
card is auto-mounted by a udev rule shipped in the rootfs
(`sysdrv/tools/board/eudev/rules/61-sd-cards-auto-mount.rules`), covering
vfat/exfat/ntfs/ext2/3/4.

The two processes talk over `CFG_SOCKET_PATH`
(`/tmp/motionsense-stream.sock`), which the C daemon creates and the agent
dials for the live view's H264 frames. It is defined once, in `config.h`; both sides read
that name. Recording does not go through it, so a broken socket costs the
live view and nothing else.

A healthy boot looks like this:

```
$ /etc/init.d/S99motionsense status
MotionSense: running
agent: running
$ grep sdcard /proc/mounts
/dev/mmcblk1p1 /mnt/sdcard ext4 rw,noatime 0 0
$ tail -1 /mnt/sdcard/MotionSense/agent.log
[stream] connected to /tmp/motionsense-stream.sock
$ ls /mnt/sdcard/DCIM/$(date +%F)/00001/
00000.ts  00001.ts  index.m3u8
```

### Supervision

Three layers, each for a failure the one before cannot see.

**A program that exits is started again.** `S99motionsense start` runs one
loop per program, the script itself with `supervise`, which restarts the
program two seconds after it exits. `stop` ends the loop first and the loop
stops its program, so nothing comes back during an upgrade. `status` reports
the loops.

**A program that hangs resets the board.** The daemon opens `/dev/watchdog`
once the pipeline is up and feeds it only while the writer keeps storing
frames, so a hung process, a stalled capture and a blocked card all end the
same way: a reset after about 45 seconds. A clean stop disarms it; a board
waiting for its card has not armed it. The agent never touches the watchdog:
a hung page is not a reason to reset the board. The device node comes from
`&wdt` in the board's device tree.

**A board that keeps failing stops trying.** Five exits in a row, each within
a minute of its start, and the loop reboots the board. Every boot adds one to
`/userdata/motionsense/boot_count`, and five minutes of the daemon running
sets it back to zero. A boot that finds it above five starts the agent
without the daemon and sets it back to zero, so the board stays reachable and
the next power cycle tries again. `status` says so, and
`/tmp/motionsense-safe-mode` exists.

The numbers are at the top of `S99motionsense` and in `config.h`
(`CFG_WATCHDOG_TIMEOUT_S`).

### The SD card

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

### Reflashing just the app

The app is on its own partition, so iterating does not need a full reflash:

```bash
./rkflash.sh oem
```

`rkflash.sh` also accepts `boot`, `rootfs`, `userdata`, `uboot`, `loader`,
`update`, `erase`.

Pushing the binary over adb and restarting the service is faster still. Stop
the service first: a program that is only killed is started again while the
push is still writing.

---

## Board configuration

Product-specific configuration lives in its own directory in the SDK fork,
leaving upstream Luckfox files untouched:

```
project/cfg/BoardConfig_MotionSense_Pro_Max/
├── BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk
├── motionsense-oem-pre.sh                    oem trimming for this board only
├── motionsense-rootfs-post.sh                rootfs trimming for this board only
└── overlay/
    └── overlay-motionsense/etc/
        ├── motionsense/board.json
        ├── hostname, hosts, issue            the board's name
        └── TZ

sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts
sysdrv/tools/board/buildroot/motionsense_defconfig
```

The symlinks are load-bearing. `post_overlay()` and the pre-build hooks
resolve names against the board config's own directory, and `post_overlay()`
guards with `[ -d ]`, skipping a missing overlay silently. Without them the
build succeeds while dropping the vendor init scripts from the image.

The board config is not in `./build.sh lunch`'s numbered menu — that list is
hardcoded in `build.sh`. Pick it through the last entry, `custom`, which lists
everything matching `BoardConfig_*/BoardConfig*.mk`. The index (15 above) will
shift if board configs are added or removed.

### Partitions

```
256K(env) 256K(idblock) 512K(uboot) 512K(misc) 8M(recovery) 6M(boot) 48M(rootfs) 65024K(oem) 512K(vnvm) 130560K(userdata)
```

255MB of the 256MB SPI NAND. Measured on the board:

| Partition | Size | Usable | Used |
|---|---|---|---|
| recovery | 8 MB | 8 MB | 4.02 MB |
| boot | 6 MB | 6 MB | 3.55 MB |
| rootfs | 48 MB | 36.3 MB | 18.9 MB |
| oem | 63.5 MB | 50.1 MB | 15.3 MB |
| userdata | 127.5 MB | 107.4 MB | 0.03 MB |

A UBI partition loses 12 to 20 MB to the bad-block reserve and the file
system, more as it grows.

Nothing validates images against partition sizes. An oversized image builds
and flashes without complaint and fails at boot.

**The layout is made for updating through recovery**, not A/B; see *Updates*
below. Changing the table means a reflash, and 2.0 already asks for one.

| Partition | Why |
|---|---|
| misc | holds the mark that sends the next boot into recovery |
| recovery | a kernel and a busybox system that flashes the package |
| boot | 6 MB rather than 4: display drivers will grow the kernel |
| rootfs | twice what is used; only buildroot packages land here |
| oem | the app, and room for a display process, fonts and models |
| vnvm | Rockchip's vendor storage: what belongs to this one board, such as its Ethernet address |
| userdata | the rest: holds the update package |

The order matters. `misc`, `recovery`, `vnvm` and `userdata` can never move:
U-Boot would not find the first two, the third holds what cannot be made
again, and the package is in the fourth. `boot`, `rootfs` and `oem` sit
between them, so a later update could write a new table and resize those
three against each other. Nothing does that yet.

`vnvm` is the name U-Boot and the kernel look for; another name is not found.
It is four erase blocks, twice what the format needs, against bad blocks. No
image is built for it, so neither an update package nor a whole reflash
writes to it: tried, the address U-Boot stored there on the first boot was
still there after flashing the same image again. Erasing the whole flash with
the flashing tool would clear it. The build prints "Not found image file" for
it in red, which is the packer skipping it and not a failure.

#### The Ethernet address

It is kept in `vnvm`, as item 3: twelve bytes, which is two addresses. The
board has one Ethernet port, `eth0`, and the first address is its. The second
is there because Rockchip's format has room for two ports and U-Boot checks
both: finding the second one empty it would make one up and write the item
again, our script would then find the item changed and write it back, and so
on at every boot. That is read from U-Boot's code, not tried. So the second
is filled with a fixed value, the one worked out for the name `eth1`, which
nothing on this board uses.

Three things touch the item, in this order at every boot:

1. **U-Boot** reads it and hands the first address to the kernel. Finding
   none, it makes up a random one and stores it.
2. **The kernel** uses what U-Boot handed it.
3. **`RkLunch.sh`** works out what the address should be and, if vendor
   storage holds a different one that it may replace, writes the worked-out
   one there and sets it on `eth0` at once.

The worked-out address is the first six bytes of the SHA-256 of
`motionsense eth0 <serial>`, where the serial is the chip's, from
`/proc/cpuinfo`. The first byte has its lowest bit cleared and the next one
set: a unicast, locally administered address, which is the form for an
address nobody bought. It is the same at every boot and after the whole flash
is erased. Only the first boot of a blank board starts with another address,
the random one U-Boot made up before `RkLunch.sh` had run.

What `RkLunch.sh` may replace:

| What vendor storage holds | What happens |
|---|---|
| Nothing | U-Boot stores a random address, which is then replaced |
| An address with the locally administered bit, second hex digit 2, 3, 6, 7, a, b, e or f | Replaced by the worked-out one |
| An address without it | Left alone: it is taken for one a factory wrote |
| Item 200 holding `01` | Left alone, whatever the address |

The bit alone cannot tell a random address from one somebody chose, and an
address chosen by hand ought to have it. Item 200 is the mark that says the
addresses were chosen. Rockchip's own items stop at 17, so 200 is ours. It
sits beside the addresses, and so goes wherever they go.

`ms-vendor` reads and writes vendor storage from a shell. To give a board an
address of your own, write both addresses and the mark, then reboot:

```sh
ms-vendor set 3 0a00000000010e0000000001    # eth0, then the unused second address
ms-vendor set 200 01
```

`ms-vendor set 200 00` gives the board back its worked-out address at the
next boot. `ms-vendor get 3` prints what is stored.

Tried on the Pro Max, serial `b6e432ffe46093d3`, worked-out address
`86:e2:85:8d:2e:d2`: it is on `eth0` from the first boot and comes from
U-Boot from the second; `00:11:22:33:44:55` written by hand was still there
after a reboot; `0a:00:00:00:00:01` written by hand was replaced without the
mark, stayed through two reboots with it, and was replaced once the mark was
cleared. Not tried with a cable, so not seen from a router.

#### The USB network's addresses

The USB network has two: the board's end, `usb0`, and the one the board tells
the PC to use for its end. The kernel makes up both at random each time the
gadget is created, which is at every boot. A PC names and remembers a network
card by its address, so to it the board was a new card at every boot, and
whatever had been set up for the last one, a fixed IP for instance, was gone.

`ms-hwaddr <name>` prints the address worked out for a name, in the same way
as the Ethernet one: `ms-hwaddr usb0` and `ms-hwaddr usb0-host` are these two,
and `ms-hwaddr eth0` is what `RkLunch.sh` uses.

The second is the one exception to the form: it does not have the locally
administered bit. Linux names a USB network card `usb0` when its address has
that bit and `eth0` when it does not, and Android's Ethernet service only
takes up `eth0`; with the bit, a Pixel 7 enumerated the board and then made
no use of it. An address without the bit lies in a range that was never
given to this project. It is used on the one cable between the board and the
computer or phone and nowhere else.

MotionSense builds the USB gadget itself, in its own `S50usbdevice`. The file
has the name of the vendor's script and takes its place in the image, since
what the app installs under `root/` is copied over the rootfs after the
vendor's files. The vendor's script has the kind of network card fixed as
RNDIS, which macOS does not take up, offers no NCM, and leaves the addresses
random. Ours makes two functions and nothing else: an NCM network card, which
Linux, macOS, Windows 11 and Android take up, with the two worked-out
addresses, and adb. Older Windows is not catered for. The addresses are not
kept in vendor storage: nothing reads them before this script does, and
working them out again costs nothing.

On the bus the board is `1d6b:0104`, the Linux Foundation's numbers for a
composite gadget made with Linux, with the strings `rockchip` and `rv1106g`.
Rockchip's own vendor number, which the vendor's script uses, is not ours to
give a new product number under. In Maskrom mode the board is still
`2207:110c`: that comes from the chip's ROM.

The vendor's udev rule `61-usbdevice.rules` runs `usbdevice` at every change
of USB state. That helper looks for `adb` in the configuration's name and,
finding it, would rebuild the gadget through `S50usbdevice restart`. The
Pro Max image no longer has the rule or the helper: `motionsense-rootfs-post.sh`
removes them. Our script also leaves the configuration without a name, so on
an image that still has them they do nothing.

Tried on a Pro Max: a Linux PC sees the board once at boot, some 4 s in,
takes it up with `cdc_ncm` and gets its address from it, and adb works; a
Pixel 7 showed an Ethernet connection and got its address from the board when
the same NCM card and addresses were set up by hand. Not tried: macOS and
Windows.

The same script then calls `ms-net usb0 host`. `ms-net` puts an interface in a
role, and `host` is the only one so far: the board takes a fixed address,
`172.32.0.93` with netmask `255.255.0.0` on `usb0`, and busybox's `udhcpd`
hands the computer on the other end one of `172.32.0.100` to `.109`. The
addresses are a table in `ms-net`, one line for each interface, so the board's
address and the range given out cannot drift apart. The lease carries no
router and no DNS server, so the computer's own way to the internet is left
alone, and `udhcpd` binds to the one interface it is started for. `ms-net` is
in the rootfs, not in oem, so the USB network comes up without the oem
partition. Tried on a Pro Max with a Linux PC set to obtain its address
automatically: it got `172.32.0.100` and kept its default route.

It then stays in the background. When the cable is unplugged and plugged back
in, adbd reopens its endpoints, and the kernel answers that by taking the
whole gadget off the controller: `UDC` in the gadget's configfs directory goes
empty and the board is gone from the bus, though it is running and `usb0`
still has its address. Every two seconds the script looks at `UDC` and writes
the controller's name back if it is empty. The vendor's `S99usb0config`
rebuilt the whole gadget instead, which gave it new random addresses. Tried on
a Pro Max: the PC has the board back about two seconds after the plug goes in,
with the same addresses.

Tried on a Pro Max, serial `81d0a07cd3bbb4c8`: `usb0` is `7e:94:2d:cd:97:8e`
and the PC's card is `enx500457289b23` after every boot and after the cable
is pulled and put back. With the vendor's script the PC's card had a new name
at every boot.

`userdata` is sized so that the largest possible package still fits: with
`boot`, `rootfs` and `oem` all full it is about 93 MB, in 107 MB.

### Updates

A running board is updated with a package, flashed by the recovery system.
There is no going back to the old version: a new version may have changed the
database, and the old one would then have to read it. The old system is only
needed to finish an update that lost power, and recovery does that with one
copy of each partition.

The package is a plain tar, made by `scripts/mk-update.sh` from a finished
build (`scripts/mk-release.sh` makes one beside the bundle):

| Member | Content |
|---|---|
| `manifest` | `board=` and `version=` lines |
| `SHA256SUMS` | one line per image |
| `recovery.img`, `boot.img`, `rootfs.img`, `oem.img` | all four by default, 47 MB; `--only oem` packs the app alone |

```bash
scripts/mk-update.sh                           # all four, for the board that was built
scripts/mk-update.sh --only "boot rootfs oem"  # without recovery
scripts/mk-update.sh --only oem                # the app alone
```

The board's name comes from the `board.json` the build put in the rootfs,
which is the file the board compares the package with, and the version from
`scripts/version.sh`; `--slug` and `--version` say otherwise. The file goes to
`output/release/` in the SDK.

Never `uboot`: losing power while it is written leaves a board that cannot
boot at all. Never `userdata`: it holds the configuration and the package
itself.

A package carries `recovery.img` too unless `--only` leaves it out. Recovery
cannot rewrite itself, so `ms-update` handles it from the main system, before
any mark is set: it reads the partition, and only if that differs from the
image does it write and read back. Most updates therefore leave it alone. A
power loss during the write costs nothing: the board boots as before. A file,
`/userdata/update/recovery-pending`, stays behind in that case, and while it
is there a package without `recovery.img` is refused: a mark with a broken
recovery would leave nothing to boot. Any package that carries it, which
every release package does, repairs the partition and goes on.

How an update runs:

1. The package is uploaded with `PUT /api/update`. The agent stores it as
   `/userdata/update/incoming.tar` and runs `ms-update`.
2. `update/ms-update` checks that the board has `misc` and `recovery`, that
   the manifest names this board (`name` in the board file), that every
   member is one of the four images and that the checksums match. It then
   moves the package to `update.tar`, clears the count of bad boots, writes
   `boot-recovery` 16 KB into `misc` and the board reboots. A package it
   turns down is removed and the reason goes back to the caller.
3. U-Boot sees the mark and boots `recovery` instead of `boot`.
4. `update/recovery.sh` checks the package again before erasing anything,
   then erases and writes each partition, streaming the image out of the tar.
   It leaves one line in `/userdata/update/result` (`ok: boot rootfs oem` or
   `failed: ...`) and a log beside it, clears the mark last and reboots.
5. `S99motionsense` removes any package still in `/userdata/update` at boot.

If power is lost on the way the mark is still there, so the next boot enters
recovery again and flashes from the start. A write that fails is tried three
times; a power loss does not count as a try.

The LED shows where recovery is: fast blinking while it writes, slow
blinking for five seconds after a success, steady for five seconds after a
failure.

The agent never deletes a file. Removing a refused or half-uploaded package
is `ms-update`'s job (`--discard` for the second), and cleaning up at boot is
the start script's.

The recovery script gets into the image through `RK_RECOVERY_LUNCH_SCRIPT`,
a hook added to `build.sh`: the board config names a file in its own
directory, here a symlink to `update/recovery.sh`. `RK_MISC` is
`blank-misc.img`, an empty mark; left unset it defaults to
`recovery-misc.img`, which sends the first boot into recovery with
`--wipe_all`.

Tried on the board:

- A complete update through the API; files put in `rootfs` and `oem`
  beforehand were gone afterwards.
- Packages for another board, with `uboot.img`, with a wrong checksum and
  without a manifest are refused, from a shell and through the API.
- A package damaged after it was accepted: recovery reports it and the old
  system boots untouched.
- Power pulled while `rootfs` was being written: after power returned the
  flash started over and finished.
- A package with a changed `recovery.img`: the partition read back as the
  new image, and the new recovery then flashed the rest. With an unchanged
  one the partition was left alone.
- `recovery` erased with `recovery-pending` in place, as after a power loss
  while it was written: the board booted, refused a package without
  `recovery.img`, and a default package repaired it and updated.

Not covered:

- **Anyone who can reach the agent can flash the board.** There is no
  authentication and packages are not signed. Until the agent has a login,
  this is for trusted networks only.
- A write that fails and the three tries were never seen: there is no way to
  make a good flash fail.
- What is written is not read back; only the package is checked.
- A new system that is flashed completely and still does not boot needs a
  reflash over USB.
- NAND only. The Ultra is eMMC: its table needs `misc` and `recovery`, the
  scripts need a branch that writes block devices, and it needs its own
  board file. Today it shares the Pro Max's, name included.
- No page yet. The `version` in `/api/status` tells whether an update took;
  the result file and the log are for looking at over adb.

### Device tree

`rv1106g-motionsense-pro-max.dts` includes the vendor `rv1106-luckfox-pico-pro-max-ipc.dtsi`
and overrides only what differs, so the vendor dts is never edited. Adding a
`.dts` needs no Makefile change: the kernel builds it via `make <name>.img`
through the generic `%.dtb` pattern rule, and none of the vendor luckfox dts
files are registered in `arch/arm/boot/dts/Makefile` either.

It also corrects the vendor dts, where the sdmmc node spells the property
`max-freqency`; that spelling is ignored and the controller inherits
`max-frequency = <200000000>` from `rv1106.dtsi`.

---

## Upstream deltas that cannot be moved

Product changes live in the directories above. Nine vendor files carry edits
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

Buildroot also never removes what a deselected package already installed.
`output/target/` is built up incrementally, so those files stay and are packed
into `rootfs.tar` even though the package is no longer built — deselecting ntp
left `/usr/sbin/ntpd` and `/etc/init.d/S49ntp` in the image. On an existing
tree, force the target to be rebuilt:

```bash
cd sysdrv/source/buildroot/buildroot-2023.02.6 && make target-finalize && make
```

A clean checkout never sees this: the package is simply never built.

The `sysdrv/Makefile` defconfig copy runs only when buildroot has not been
extracted yet. After changing `motionsense_defconfig` on an existing tree,
copy it in manually; otherwise the build uses a stale one:

```bash
cp sysdrv/tools/board/buildroot/*_defconfig \
   sysdrv/source/buildroot/buildroot-2023.02.6/configs/
```

---

## Releasing

`scripts/mk-release.sh` assembles a finished SDK build into the release bundle, laid out as v1.0.0 was: every image under `images/`, `LICENSE`, `THIRD-PARTY.md`, `licences/`, a `SOURCES.md` with both repositories' exact revisions filled in, a `README.md`, and a `SHA256SUMS` over all of it. It does not build; run `./build.sh` first.

```bash
project/app/motionsense/scripts/mk-release.sh --version v1.1.0
# -> output/release/MotionSense-v1.1.0-luckfox-pico-pro-max-img.zip
# -> output/release/MotionSense-v1.1.0-luckfox-pico-pro-max-update.tar
```

The zip is for flashing a board over USB. The tar is the update package for a running board, made by `scripts/mk-update.sh`; see *Updates*.

The board defaults to whatever `.BoardConfig.mk` points at and is checked against `--board`, so one board's images cannot end up in another's bundle. The board slug in the file name comes from `slug_for()` in the script; a new board is one more line there.

The version comes from `scripts/version.sh`: `$MS_VERSION` if set, else the tag on HEAD, else `dev-<short sha>`, with `-dirty` when there are uncommitted changes. Every build of the agent asks the same script and compiles the answer in, so `version` in `/api/status` is what the image was built from. The release workflow sets `MS_VERSION` for the build, because the tag is only placed on this repository when the release is published.

The script also checks that the two binaries in `project/app/out/bin` are byte-identical to those in `output/out/oem/usr/bin` and that `oem.img` is not older than them. That targets one specific failure: when build_app dies part-way (no `go`, say), `./build.sh firmware` packages the empty `app_out` into oem and reports success, and the flashed board has no MotionSense.

The SDK repository's `.github/workflows/release.yml` runs the same steps when a `motionsense-vX.Y.Z` tag is pushed: build inside the `.devcontainer/Dockerfile` image, cache `dl/` and `.buildroot-ccache`, call this script, then publish as `vX.Y.Z` on the MotionSense repository with the tag placed on the submodule commit that SDK commit points at. It needs the SDK repository secret `MOTIONSENSE_RELEASE_TOKEN`, a fine-grained token with Contents read/write on MotionSense only. `workflow_dispatch` builds without publishing. For more boards, add a `board` / `slug` line to the workflow matrix.

The release notes are chosen as follows:

- If this repository has `docs/releases/vX.Y.Z.md` (at the submodule commit the SDK points to), it is the body and the release is published at once. Versions whose notes are written ahead of time go this way, with the notes reviewed alongside the code.
- No such file and a patch version (`vX.Y.Z`, Z above 0): GitHub's generated change list, published at once.
- No such file and a minor or major version (`vX.Y.0`): the assets are uploaded but the release is created as a **draft**, to be written up on GitHub and published by hand. A draft creates no tag; the tag is placed on the same commit when it is published.

In every case the body ends with the exact commits of both repositories. Every published version keeps a copy of its notes under `docs/releases/`, matching the text on GitHub. Beside it is a Chinese copy with `_cn` in its name, like every document's; the release itself carries the English text.

---

## Verified

A full image built from this tree has been flashed to a Pico Pro Max and run:
the board comes up on `rv1106g-motionsense-pro-max.dts`, the SD card auto-mounts
read-write, both daemons autostart, the ISP initialises the sensor at
2304x1296, HLS segments and the per-day `EventLogs.db` land in `DCIM`, the
agent connects to the frame socket, and `/api/stream` delivers 15.0 fps at
44.7KB per frame.

## Licensing

`../LICENSE` is MIT and covers the code written here. `THIRD-PARTY.md` draws the
boundary against everything else: the Rockchip OSD sources (3-clause BSD), the
DejaVu font, Video.js (Apache-2.0), media-server (MIT, a submodule), and the
Rockchip media libraries, which are referenced but not distributed.

---

Written by Claude (Opus 5) from the SDK sources and from testing on a Luckfox
Pico Pro Max. Reviewed by ZIXUAN ZHU.
