# 改了 buildroot 配置之后

[English](buildroot-changes.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

镜像里有哪些 package 是在一个 fragment 里声明的，由一个脚本把它变成 buildroot 的配置；怎么做、为什么这样做，见 [build/dependencies_cn.md](../build/dependencies_cn.md)。在已经构建过的目录树上，还有两件事要手动做。

Buildroot 从不移除已取消选择的 package 之前安装的内容。`output/target/` 是增量构建的，因此这些文件会保留下来并被打包进 `rootfs.tar`，尽管该 package 已不再构建——取消选择 ntp 后，镜像中仍留有 `/usr/sbin/ntpd` 和 `/etc/init.d/S49ntp`。在已有目录树上，强制重建 target：

```bash
cd sysdrv/source/buildroot/buildroot-2023.02.6 && make target-finalize && make
```

全新的检出不会遇到这个问题：该 package 根本不会被构建。

`sysdrv/Makefile` 中的 defconfig 复制只在 buildroot 尚未解压时运行。在已有目录树上修改 `motionsense_defconfig` 后，需要手动复制进去；否则构建会使用过时的版本：

```bash
cp sysdrv/tools/board/buildroot/*_defconfig \
   sysdrv/source/buildroot/buildroot-2023.02.6/configs/
```
