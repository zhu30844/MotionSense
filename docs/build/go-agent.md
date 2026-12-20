# The Go agent

English | [简体中文](go-agent_cn.md)

[docs](../README.md) / [build](README.md)

Last edited: 2026-12-20

```
GOOS=linux GOARCH=arm GOARM=7 CGO_ENABLED=0 go build -trimpath -ldflags="-s -w"
```

No CGO is needed: `modernc.org/sqlite` is a pure-Go implementation, so the
binary is static and does not link against uclibc. `-s -w -trimpath` takes it
from 15.7MB to 11MB.

The Makefile builds the agent after `MAROC_STRIP_DEBUG_SYMBOL`, keeping the Go
binary out of that step; it runs GNU `strip`.

`-buildvcs=false` is required. Go otherwise runs git to stamp the commit into
the binary and fails the build where the user does not own the checkout, which
covers `docker run` as root and most CI:

```
fatal: detected dubious ownership in repository at '.../project/app/motionsense'
error obtaining VCS status: exit status 128
```

`agent/` has no `vendor/` directory, so a cold build downloads modules and
needs network access.

The agent listens on `:80` as root and on `:3000` otherwise, serves the web
assets embedded via `go:embed`, and reads frames from the C daemon over
`/tmp/motionsense-stream.sock`. It tolerates
starting before the C daemon: a missing database is logged and skipped, and
the socket reader retries.
