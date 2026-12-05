# Where dependencies come from

English | [简体中文](dependencies_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-05

| Dependency | Source | Ships in |
|---|---|---|
| `librockit`, `librkaiq`, `librockchip_mpp`, `librga` | `output/out/media_out` (SDK build) | `/oem/usr/lib` |
| `libsqlite3`, `libcjson`, `libfreetype`, `libiconv` | buildroot sysroot | `/usr/lib` (rootfs) |
| `libhls`/`libmpeg` (`3rdparty/media-server`, submodule), `libosd` (`3rdparty/osd`) | built from source, static | linked in |

## Rockchip libraries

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

## media-server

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
directories in [parallelism.md](parallelism.md).

No shared library is packaged by this app. Everything it needs is already in
the image, so `install()` of the Rockchip `.so` files is skipped whenever
`MS_RK_MEDIA_DIR` is set.
