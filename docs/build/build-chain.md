# The build chain

English | [简体中文](build-chain_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-05

This is how MotionSense is built. How to put an app of your own into the
SDK's build, on any board, is in
[the post on the app build](../blog/sdk-app-build.md).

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

## build_firmware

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

### Who owns the files in the image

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
