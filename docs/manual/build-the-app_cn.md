# 仅构建应用

[English](build-the-app.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

```bash
cd project/app/motionsense
make            # both binaries, staged into project/app/out
make c-daemon   # C only
make go-agent   # Go only
make clean
make info       # prints the resolved toolchain / media / output paths
```

`go-agent` 依赖 `c-daemon` 纯粹是为了排序：`Makefile.param` 设置了 `MAKEFLAGS += -j`，没有这个依赖，两者会产生竞争，`MAROC_STRIP_DEBUG_SYMBOL` 可能会处理到一个写了一半的 agent 二进制文件。

之后在 SDK 根目录运行 `./build.sh firmware` 重新打包镜像。

## 独立构建（不生成镜像，仅二进制文件）

```bash
cd project/app/motionsense
cmake -S . -B build && cmake --build build -j
```

工具链按以下顺序解析：显式的 `-DCMAKE_C_COMPILER`（SDK 构建会传入），然后是 `$LF_TOOLCHAIN`，再然后是相对于本目录树在 SDK 中位置的 `../../../tools/linux/toolchain/...`。工具链已不再 vendor 在本仓库中。

独立构建还需要 `vendor/` 下的 Rockchip 库，它们不在仓库中——见 [build/dependencies_cn.md](../build/dependencies_cn.md#rockchip-库) 的 *Rockchip 库*一节。用以下命令填充一次：

```bash
./scripts/sync-vendor.sh            # or: ./scripts/sync-vendor.sh <sdk-path>
```

## 以前的构建留下的东西

有两个目录会留着以前的构建放进去的东西，所以应用不再安装的文件仍然会被打包：各应用安装到的 `project/app/out`，以及拼装 oem 分区的 `output/out/oem`。改了 `RK_APP_TYPE`，或者从安装清单里去掉了某个文件之后，构建前要执行 `./build.sh clean app` 并删掉 `output/out/oem`。漏掉后者，曾让一个不含 rkipc 的镜像里仍然带着 rkipc 的 `RkLunch-stop.sh`、一个字体和两个库。CI 是从空目录构建的，不受影响。
