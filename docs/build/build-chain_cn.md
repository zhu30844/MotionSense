# 构建链

[English](build-chain.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-05

这里讲的是 MotionSense 怎么构建。怎么把自己的应用放进 SDK 的构建，对任何板子都适用的做法，见[讲应用构建的那篇](../blog/sdk-app-build_cn.md)。

`./build.sh` 运行 SDK 的常规流水线。MotionSense 在 app 阶段进入其中：

`./build.sh` 先运行 `build_all`，再运行 `build_save`：

```
build_all
  ├─ build_sysdrv    u-boot, kernel, buildroot   -> output/out/{sysdrv_out,rootfs_uclibc_rv1106}
  ├─ build_media     Rockchip media libraries    -> output/out/media_out
  ├─ build_app       project/app/Makefile        -> output/out/app_out
  └─ build_firmware  staging, images, update.img -> output/image
build_save                                       -> IMAGE/<name>_<date>_RELEASE_TEST
```

添加本应用无需修改 SDK 中的任何内容：`project/app/Makefile` 会发现任何包含 `Makefile` 的子目录。

```
build_app
  └─ $(wildcard ./*/Makefile) finds motionsense/Makefile
       ├─ c-daemon: cmake configure + build + install -> install-sdk/
       │            MAROC_COPY_PKG_TO_APP_OUTPUT      -> project/app/out/{bin,share}
       └─ go-agent: go build                          -> project/app/out/bin/
     project/app/out -> output/out/app_out
```

## build_firmware

分区镜像在这一步组装。顺序很重要，因为每一步都为下一步提供输入：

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

在这一序列中会运行四个板级配置 hook，它们都相对于板级配置自身所在目录解析：

| 变量 | 时机 | 本开发板 |
|---|---|---|
| `RK_PRE_BUILD_OEM_SCRIPT` | oem staging 填充完成之后、`oem.img` 之前 | `motionsense-oem-pre.sh` |
| `RK_POST_BUILD_SCRIPT` | `oem.img` 之后、overlay 之前 | `motionsense-rootfs-post.sh` |
| `RK_POST_OVERLAY` | 在此之后，覆盖到 rootfs staging 上 | `overlay-motionsense` |
| `RK_PRE_BUILD_USERDATA_SCRIPT` | userdata staging 之后、`userdata.img` 之前 | 未设置 |

oem hook 是从镜像中剔除文件的位置：它在所有内容复制进 staging 目录之后、文件系统生成之前，对该目录运行。`motionsense-oem-pre.sh` 用它删除 media 构建安装的 demo 和测试二进制文件。

`motionsense-rootfs-post.sh` 对 rootfs staging 做同样的事，处理 buildroot 选项去不掉的东西：libv4l 工具里的几个 compliance 工具、`ssh-keyscan`，以及厂商为它的 USB gadget 准备的 udev 规则和这条规则运行的辅助脚本。它还让 dhcpcd 不去管 `usb0`，因为这个接口的地址是固定的。

### 镜像里的文件归谁

构建是以普通用户的身份运行的，厂商的打包脚本指望 fakeroot 把文件变成 root 的：它在 fakeroot 下先 `chown -R 0:0`，再运行 `mkfs.ubifs`。SDK 里的 `mkfs.ubifs` 是静态链接的，fakeroot 管不到它，所以 rootfs、oem 和 userdata 里的每个文件都成了构建用户的，在板子上是 uid 1000，连 `/etc/shadow` 和 `/root` 也是。厂商自己的 `S50sshd` 里对 `/var/empty` 的那句 `chown` 就是为此而加的：不这样 sshd 起不来。

修法是换一个 fakeroot 管得到的 `mkfs.ubifs`。`buildroot-packages.fragment` 里的 `BR2_PACKAGE_HOST_MTD` 让 buildroot 为构建机编一个动态链接的，`mkfs_ubi.sh` 在它存在时就用它；这样厂商在 fakeroot 下做的 `chown` 就起到了它本来该起的作用，每个分区的顶层目录也包括在内。用 `sudo` 运行构建不是办法：Luckfox 自己的说明就警告不要这样做，而且它会在检出目录里到处留下 root 的文件。最先试的是 `mkfs.ubifs -U`：它能让每个文件归 root，但管不到文件系统的起始目录。

在 Pro Max 上试过：刷入 rootfs 和 oem 之后，上面没有任何东西属于 uid 1000，顶层目录也一样，sshd 用 buildroot 自带的脚本就能启动。没看过的：eMMC 板子用的 ext4 镜像。

注意 vendor 的命名：函数名是 `__RUN_POST_BUILD_USERDATA_SCRIPT`，但它读取的变量是 `RK_PRE_BUILD_USERDATA_SCRIPT`。

`build_mkimg` 根据 `RK_PARTITION_FS_TYPE_CFG` 选择文件系统，根据 `RK_PARTITION_CMD_IN_ENV` 确定大小。对 ubifs，它调用 `sysdrv/tools/pc/mtd-utils/mkfs_ubi.sh`，后者构建三个变体（page/block 为 2KB/128KB、2KB/256KB、4KB/256KB），并将与默认几何参数匹配的那个符号链接为 `<name>.img`。
