# MotionSense manual

English | [简体中文](README_cn.md)

[docs](../README.md)

Last edited: 2026-12-13

What to type, and in what order: building and flashing an image, building
only the app, what to do after buildroot's configuration changes, connecting
to a board, pushing to one that is running, updating one with a package,
making a release. How the build works and how the SDK is laid out is in
[`build/`](../build/README.md).

## Index

| Document | What it holds |
|---|---|
| [Building and flashing an image](build-and-flash.md) | From the clone to a flashed board |
| [Building only the app](build-the-app.md) | The two programs without the image, inside the SDK or by themselves |
| [After changing buildroot's configuration](buildroot-changes.md) | What a tree that was built before needs done by hand |
| [Connections](connections.md) | Ethernet, USB and the serial console, and what each is for |
| [Pushing to a running board over adb](push-to-a-board.md) | The `ms` commands, checking a push, and reflashing just the app |
| [Updating a running board](update-a-board.md) | Making an update package, sending it and checking the result |
| [Containers as a toolbox](containers.md) | Tools from the devcontainer or a throwaway image, without installing them |
| [Releasing](releasing.md) | Assembling the release bundle from a finished build |
| [The blog site](blog-site.md) | How `docs/blog/` is published on GitHub Pages, and how to build it locally |
