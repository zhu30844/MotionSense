# Releasing

English | [简体中文](releasing_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

`scripts/mk-release.sh` assembles a finished SDK build into the release bundle, laid out as v1.0.0 was: every image under `images/`, `LICENSE`, `THIRD-PARTY.md`, `licences/`, a `SOURCES.md` with both repositories' exact revisions filled in, a `README.md`, and a `SHA256SUMS` over all of it. It does not build; run `./build.sh` first.

```bash
project/app/motionsense/scripts/mk-release.sh --version v1.1.0
# -> output/release/MotionSense-v1.1.0-luckfox-pico-pro-max-img.zip
# -> output/release/MotionSense-v1.1.0-luckfox-pico-pro-max-update.tar
```

The zip is for flashing a board over USB. The tar is the update package for a running board, made by `scripts/mk-update.sh`; how to use it is in [update-a-board.md](update-a-board.md).

The board defaults to whatever `.BoardConfig.mk` points at and is checked against `--board`, so one board's images cannot end up in another's bundle. The board slug in the file name comes from `slug_for()` in the script; a new board is one more line there.

The version comes from `scripts/version.sh`: `$MS_VERSION` if set, else the tag on HEAD, else `dev-<short sha>`, with `-dirty` when there are uncommitted changes. Every build of the agent asks the same script and compiles the answer in, so `version` in `/api/status` is what the image was built from. The release workflow sets `MS_VERSION` for the build, because the tag is only placed on this repository when the release is published.

The script also checks that the two binaries in `project/app/out/bin` are byte-identical to those in `output/out/oem/usr/bin` and that `oem.img` is not older than them. That targets one specific failure: when build_app dies part-way (no `go`, say), `./build.sh firmware` packages the empty `app_out` into oem and reports success, and the flashed board has no MotionSense.

The SDK repository's `.github/workflows/release.yml` runs the same steps when a `motionsense-vX.Y.Z` tag is pushed: build inside the `.devcontainer/Dockerfile` image, cache `dl/` and `.buildroot-ccache`, call this script, then publish as `vX.Y.Z` on the MotionSense repository with the tag placed on the submodule commit that SDK commit points at. It needs the SDK repository secret `MOTIONSENSE_RELEASE_TOKEN`, a fine-grained token with Contents read/write on MotionSense only. `workflow_dispatch` builds without publishing. For more boards, add a `board` / `slug` line to the workflow matrix.

The release notes are chosen as follows:

- If this repository has `docs/releases/vX.Y.Z.md` (at the submodule commit the SDK points to), it is the body and the release is published at once. Versions whose notes are written ahead of time go this way, with the notes reviewed alongside the code.
- No such file and a patch version (`vX.Y.Z`, Z above 0): GitHub's generated change list, published at once.
- No such file and a minor or major version (`vX.Y.0`): the assets are uploaded but the release is created as a **draft**, to be written up on GitHub and published by hand. A draft creates no tag; the tag is placed on the same commit when it is published.

In every case the body ends with the exact commits of both repositories. Every published version keeps a copy of its notes under `docs/releases/`, matching the text on GitHub. Beside it is a Chinese copy with `_cn` in its name, like every document's; the release itself carries the English text.
