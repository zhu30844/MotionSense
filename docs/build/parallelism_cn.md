# 构建并行度

[English](parallelism.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-05

Buildroot 会把自己串行化。除非每个 package 都有独立的 target 和 host 目录，否则其 Makefile 会声明 `.NOTPARALLEL`，于是无论主机有多少核，package 都严格逐个构建；板级配置开启了这种隔离：

```
BR2_PER_PACKAGE_DIRECTORIES=y
```

切换此项会改变输出布局，因此 buildroot 必须从空目录树开始构建。`./build.sh clean rootfs` 不够——它会保留 `output/{build,host,staging,target}`，随后第一个 package 会在 rsync 中以 `mkdir .../per-package/<pkg>/target failed` 失败。在更改后的首次构建之前，需手动删除 `sysdrv/source/buildroot/buildroot-2023.02.6/output` 及其 `.config`。按 buildroot 自己的说法，该功能也仍属实验性质：一个暗中依赖了某个从未声明为依赖项的 package，今天能构建成功，在隔离下则会失败。

job 数来自 `RK_JOBS`，默认是主机核数的四分之三。用 `LF_JOBS` 覆盖，而不是 `RK_JOBS`——`build.sh` 顶部的 `unset_env_config_rk` 会清空环境中找到的每个 `RK_*`，因此调用方传入的 `RK_JOBS` 在应用默认值之前就已经没了：

```bash
LF_JOBS=$(nproc) ./build.sh rootfs
```

调高它意义不大。在一台 24 核主机上测量，从空 output 目录构建 rootfs，ccache 已预热：

| jobs | 耗时 |
|---|---|
| 12 | 148 s |
| 18（默认） | 146 s |
| 24 | 144 s |
| 32 | 144 s |

整个范围内相差四秒。负载峰值约为 7-13，远未接近核数，因为限制这次构建的是依赖图以及每个 package 的串行部分——configure、install、per-package rsync——而不是并行槽位的数量。想在构建期间让机器保持可用时才设置 `LF_JOBS`，而不是为了让构建更快。

`BR2_JLEVEL` 并不是它看上去那样的开关。当 `MAKEFLAGS` 已带有 `-j` 时，Buildroot 会省略自己的 `-j`，而 `sysdrv/Makefile` 总是传入 `-j$(SYSDRV_JOBS)`，因此 package 的子 make 从该 jobserver 获得并行度——`.NOTPARALLEL` 只串行化声明它的那个 make，不影响递归调用的 make。`BR2_JLEVEL` 仍然控制的是在 buildroot 目录树内手动运行的裸 `make`，这正是调试单个 package 的方式；vendor 基线将其固定为 4，fragment 将其设为 0（每个 CPU 一个 job，再加一）。
