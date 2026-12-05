# Updating a running board

English | [简体中文](update-a-board_cn.md)

[docs](../README.md) / [manual](README.md)

Last edited: 2026-12-05

A board that is running is updated with one file, an update package: make
it, send it, and the board reboots and flashes itself. Why it is built this
way, and what happens inside, is in [updates.md](../design/updates.md).

## Make the package

From the SDK, after a finished `./build.sh`:

```bash
scripts/mk-update.sh                           # all four, for the board that was built
scripts/mk-update.sh --only "boot rootfs oem"  # without recovery
scripts/mk-update.sh --only oem                # the app alone
```

The board's name comes from the `board.json` the build put in the rootfs,
which is the file the board compares the package with, and the version from
`scripts/version.sh`; `--slug` and `--version` say otherwise. The file goes to
`output/release/` in the SDK.

The script is in this repository, so from the SDK's root it is
`project/app/motionsense/scripts/mk-update.sh`.

## Send it

Through the agent, from any machine that reaches the board. Over the USB
network the board is `172.32.0.93`:

```bash
curl -T MotionSense-dev-1234abc-luckfox-pico-pro-max-update.tar http://172.32.0.93/api/update
```

`-T` sends the file as the body of a `PUT`. The answer is `202`, and the board
stops answering about 2 s later.

Or from a shell, when the agent is not there to take it:

```bash
ssh root@172.32.0.93 'cat > /userdata/update/incoming.tar' < MotionSense-dev-1234abc-luckfox-pico-pro-max-update.tar
ssh root@172.32.0.93 /oem/usr/bin/ms-update /userdata/update/incoming.tar
```

`ms-update` is given by its full path because a command run over ssh does not
have `/oem/usr/bin` on its `PATH`. It prints `package stored, the next boot
flashes it` and reboots the board.

## Check the result

```bash
ssh root@172.32.0.93 cat /userdata/update/result         # ok: boot rootfs oem
ssh root@172.32.0.93 cat /userdata/update/recovery.log
curl -s http://172.32.0.93/api/status                    # "version" is the new one
```

The result is one line, `ok:` and what was written, or `failed:` and why. The
log has a line for each partition, with the seconds since recovery started:

```
6.20 writing boot to /dev/mtd5
7.46 writing rootfs to /dev/mtd6
14.20 writing oem to /dev/mtd7
21.42 ok: boot rootfs oem
```

Measured over the USB network on a Pro Max:

| Package | Size | Upload | Answering again, after the upload returned |
|---|---|---|---|
| `--only boot` | 3.6 MB | 2 s | 30 s |
| all four | 47 MB | 21 s | 63 s |

## When it is refused

A package that is turned down gets `422`, with the reason as the body, and
leaves nothing on the board:

```
ms-update: package is for some-other-board, this board is luckfox-pico-pro-max
ms-update: not an update package: no manifest
```

The other reasons, and what is checked, are in
[updates.md](../design/updates.md).

## Afterwards

- **ssh will refuse the board** after a package that carried `rootfs`: the
  board has made itself a new host key. `ssh-keygen -R 172.32.0.93` forgets
  the old one.
- **What is in `/userdata` stays.** A package never writes that partition.
- **A power cut during the flash is not a failure.** The board starts the
  flash again at the next boot; [updates.md](../design/updates.md) has how.

Run for this page, on a Pro Max: the package of all four and the one with
`--only boot`, both ways of sending, the two refusals, and the checks. Not
run for this page: the other two `--only` forms; `ms-update --no-reboot`,
which its usage line offers; the `409` an upload gets while another update
is under way; a power cut, which was tried when the update was built.
