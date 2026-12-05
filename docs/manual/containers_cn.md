# 把容器当工具箱

[English](containers.md) | 简体中文

[docs](../README_cn.md) / [manual](README_cn.md)

最后编辑：2026-12-05

devcontainer 或一个用完即弃的镜像，可以让你用上各种工具而无需安装到主机上。

```bash
# JS syntax check with no node on the host
docker run --rm -v "$PWD/static/js":/js node:20-alpine node --check /js/app.js

# remove build artefacts owned by root
docker run --rm -v "$PWD":/x alpine:latest rm -rf /x/build-output
```

访问 `/dev` 和串口需要 `--privileged -v /dev:/dev`，这就是 SDK 的 devcontainer 声明了它们的原因。在条件允许时，把你的用户加入 `dialout` 是更好的做法——容器的这个标志会把主机上的所有设备都交给容器。

有时容器是唯一可行的途径：`upgrade_tool` 在这台主机上段错误，而在容器里运行正常。同一个二进制，区别在用户空间。
