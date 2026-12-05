# 依赖来源

[English](dependencies.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-05

| 依赖 | 来源 | 所在位置 |
|---|---|---|
| `librockit`、`librkaiq`、`librockchip_mpp`、`librga` | `output/out/media_out`（SDK 构建） | `/oem/usr/lib` |
| `libsqlite3`、`libcjson`、`libfreetype`、`libiconv` | buildroot sysroot | `/usr/lib`（rootfs） |
| `libhls`/`libmpeg`（`3rdparty/media-server`，submodule）、`libosd`（`3rdparty/osd`） | 从源码构建，静态 | 链接进二进制 |

## Rockchip 库

由 `MS_RK_MEDIA_DIR` 选择：设置时——SDK 的 `Makefile` 会设置——应用针对 `output/out/media_out` 构建，跟随 SDK 刚刚构建出的内容。未设置时，回退到 `vendor/`。

`vendor/` 下的 Rockchip 库不在仓库中。`scripts/sync-vendor.sh` 会把它们拷入，从 SDK 检出中提取库和头文件。它读取 `media/`，SDK 在那里以源码形式提供这些内容，因此一个普通的 SDK 克隆就足够，无需构建 SDK。

只有独立构建需要它。SDK 的应用构建读取 `output/out/media_out`。

该脚本复制四个 `.so` 文件及其头文件。它不复制 `.a` 归档或 `librockit_full/tiny.so`；没有任何东西链接它们。

发行版库来自 `cmake/SystemLibs.cmake`，它从 buildroot sysroot 导入这些库，使用与 vendor 副本相同的 CMake target 名称（`sqlite3::sqlite3`、`freetype::freetype`、`iconv::iconv`），另有 `cjson::cjson`。

## media-server

`3rdparty/media-server` 是 ireader/media-server 的 submodule，固定在 `ea53ac6`，保持原样不改。只编译 `libmpeg` 和 `libhls`；该项目的其余部分（flv、mov、mkv、dash、rtsp 等）不使用。构建胶水代码由我们编写，位于 `cmake/MediaServer.cmake`，因为 submodule 无法携带本地文件。

有一个文件没有原样使用。`hls_media_input()` 对 DTS 连续性的断言方式不允许 `duration == 0`——即"每个关键帧切一个分段"，这正是 `storage.c` 所用的方式，也是 `hls_duration_s` 默认值 0 所选的方式。打过补丁的副本位于 `3rdparty/media-server-local`，`cmake/MediaServer.cmake` 用它代替 submodule 中的文件进行编译，因此 submodule 永远不会显示为 dirty。版本升级后如何刷新它，见该目录下的 README。Release 构建定义了 `NDEBUG`，会把该断言编译掉，因此这只影响 `-DCMAKE_BUILD_TYPE=Debug` 构建，后者在录制一开始就会 abort。

升级固定版本时，应匹配 `libmpeg/source`、`libmpeg/include` 和 `libhls/include` 的 tree hash，而不是单个文件。只匹配 `hls-media.c` 会选中 `8928fa5`，即这个很少改动的文件在上游的最新修订；在那个版本中，其余 48 个文件里有 20 个不同，生成的二进制文件小 8KB。在 `ea53ac6`，49 个被编译文件中有 48 个与之前 vendor 的副本逐字节相同。

本应用需要哪些 buildroot package，声明在 `buildroot-packages.fragment` 中，放在应用里，而不是放在远离需要它的代码的某个 SDK 文件中。SDK 把 `RK_BUILDROOT_DEFCONFIG` 作为 make target 直接传给 buildroot，因此 buildroot 需要一个完整的 defconfig，且没有接入任何 fragment 机制；fragment 通过以下命令应用：

```bash
./scripts/gen-buildroot-defconfig.sh
```

它从 `luckfox_pico_defconfig` 加上声明的 package 重新生成 `sysdrv/tools/board/buildroot/motionsense_defconfig`，并刷新已解压的 buildroot 目录树中的副本。编辑 fragment 后运行它，然后重新构建。它是单独的步骤而不是构建 hook，因为 defconfig 在 SDK 的 sysdrv 阶段就被使用，早于本应用能注册的任何 hook。

fragment 里有两项不是 package。一项指向 `busybox.fragment`，buildroot 把它叠在厂商的 busybox 配置上，它关掉 telnet 的客户端和服务端（登录走 ssh），以及 `inetd`、`dnsd`、`crond`、`tftp` 和 `wget`，并为 `ms-net` 打开 `udhcpd`。另一项是 root 的密码，写成 MD5 哈希：工具链的 uClibc 编译时没有带 SHA-256 的 `crypt()`，而 buildroot 对明文密码用的正是这种哈希，sshd 会拒绝这样的密码。要去掉 busybox 装过的东西，buildroot 必须从空的 `output` 重新构建，原因见 [parallelism_cn.md](parallelism_cn.md) 里讲 per-package 目录的部分。

本应用不打包任何共享库。它所需的一切都已在镜像中，因此只要设置了 `MS_RK_MEDIA_DIR`，就会跳过 Rockchip `.so` 文件的 `install()`。
