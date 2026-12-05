# After changing buildroot's configuration

English | [简体中文](buildroot-changes_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

Which packages the image has is declared in a fragment, and a script turns
that into buildroot's configuration; how, and why, is in
[build/dependencies.md](../build/dependencies.md).
On a tree that has been built before, two more things are needed by hand.

Buildroot never removes what a deselected package already installed.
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
