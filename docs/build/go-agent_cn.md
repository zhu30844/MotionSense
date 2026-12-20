# Go agent

[English](go-agent.md) | 简体中文

[docs](../README_cn.md) / [build](README_cn.md)

最后编辑：2026-12-20

```
GOOS=linux GOARCH=arm GOARM=7 CGO_ENABLED=0 go build -trimpath -ldflags="-s -w"
```

不需要 CGO：`modernc.org/sqlite` 是纯 Go 实现，因此二进制文件是静态的，不链接 uclibc。`-s -w -trimpath` 把它从 15.7MB 缩小到 11MB。

Makefile 在 `MAROC_STRIP_DEBUG_SYMBOL` 之后构建 agent，使 Go 二进制文件不经过这一步；该步骤运行的是 GNU `strip`。

必须加 `-buildvcs=false`。否则 Go 会运行 git 把 commit 写入二进制文件，并在用户不拥有该检出目录时让构建失败，这包括以 root 身份 `docker run` 以及大多数 CI：

```
fatal: detected dubious ownership in repository at '.../project/app/motionsense'
error obtaining VCS status: exit status 128
```

`agent/` 没有 `vendor/` 目录，因此冷构建会下载模块，需要网络访问。

agent 以 root 运行时监听 `:80`，否则监听 `:3000`，提供通过 `go:embed` 嵌入的 Web 资源，并通过 `/tmp/motionsense-stream.sock` 从 C 守护进程读取帧。它容许先于 C 守护进程启动：数据库缺失时会记录日志并跳过，socket 读取端会重试。
