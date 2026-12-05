# 发布

[English](releasing.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

`scripts/mk-release.sh` 把一次已完成的 SDK 构建装配成发布包，布局与 v1.0.0 相同：`images/` 下的全部镜像、`LICENSE`、`THIRD-PARTY.md`、`licences/`、填好两个仓库精确 revision 的 `SOURCES.md`、一份 `README.md`，以及覆盖所有文件的 `SHA256SUMS`。它不做构建；先跑 `./build.sh`。

```bash
project/app/motionsense/scripts/mk-release.sh --version v1.1.0
# -> output/release/MotionSense-v1.1.0-luckfox-pico-pro-max-img.zip
# -> output/release/MotionSense-v1.1.0-luckfox-pico-pro-max-update.tar
```

zip 用来通过 USB 烧录板子。tar 是给运行中的板子用的升级包，由 `scripts/mk-update.sh` 打出；怎么用见 [update-a-board_cn.md](update-a-board_cn.md)。

板型默认取 `.BoardConfig.mk` 指向的目录，并与 `--board` 核对，所以不会把一块板的镜像装进另一块板的包里。文件名里的板型简称来自脚本内的 `slug_for()`，新板型在那里加一行。

版本号来自 `scripts/version.sh`：设置了 `$MS_VERSION` 就用它，否则取 HEAD 上的 tag，再否则是 `dev-<短 sha>`，有未提交的改动时加上 `-dirty`。agent 的每一种构建方式都问同一个脚本，并把结果编进程序，所以 `/api/status` 里的 `version` 就是镜像构建自哪个版本。发布流程在构建时设置 `MS_VERSION`，因为 tag 要到发布时才会打到这个仓库上。

脚本还会核对 `project/app/out/bin` 里的两个二进制与 `output/out/oem/usr/bin` 里的逐字节一致、`oem.img` 不早于它们。这是针对一类具体的失败：build_app 中途失败（例如没有 go）时，`./build.sh firmware` 会把空的 `app_out` 打进 oem 并报成功，刷出来的板子上没有 MotionSense。

SDK 仓库的 `.github/workflows/release.yml` 在推送 `motionsense-vX.Y.Z` tag 时跑同样的流程：在 `.devcontainer/Dockerfile` 的镜像里构建、缓存 `dl/` 和 `.buildroot-ccache`、调用本脚本，然后以 `vX.Y.Z` 在 MotionSense 仓库发布，tag 打在 SDK 该提交所指向的子模块 commit 上。需要在 SDK 仓库配置 secret `MOTIONSENSE_RELEASE_TOKEN`（只对 MotionSense 仓库有 Contents 读写权限的 fine-grained token）。`workflow_dispatch` 只构建不发布。多板型时在 workflow 的 matrix 里各加一行 `board` / `slug`。

发布说明按下面的规则决定：

- 本仓库里存在 `docs/releases/vX.Y.Z.md`（以 SDK 所指向的子模块 commit 为准），就用它做正文，直接发布。想提前写好的版本走这条路，说明和代码一起进仓库。
- 没有这个文件、且是补丁版（`vX.Y.Z`，Z 大于 0）：用 GitHub 自动生成的改动列表，直接发布。
- 没有这个文件、且是小版本或大版本（`vX.Y.0`）：资产照常上传，但建成 **draft**，在 GitHub 上写完说明再点 Publish。draft 不建 tag，tag 在 Publish 时打在同一个 commit 上。

三种情况正文末尾都会附上两个仓库的精确 commit。已发布的版本都在 `docs/releases/` 下留一份，内容与 GitHub 上的正文一致。它旁边还有一份文件名带 `_cn` 的中文版，和所有文档一样；发布页上用的是英文那份。
