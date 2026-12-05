# Containers as a toolbox

English | [简体中文](containers_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

The devcontainer, or a throwaway image, gets you tools without installing them
on the host.

```bash
# JS syntax check with no node on the host
docker run --rm -v "$PWD/static/js":/js node:20-alpine node --check /js/app.js

# remove build artefacts owned by root
docker run --rm -v "$PWD":/x alpine:latest rm -rf /x/build-output
```

Access to `/dev` and the serial port needs `--privileged -v /dev:/dev`, which
is why the SDK devcontainer declares them. Adding your user to `dialout` is the
better answer where it is an option — the container flag hands the container
every device on the host.

Containers are sometimes the only path that works: `upgrade_tool` segfaults on
this host and runs correctly in the container. Userspace difference, same
binary.
