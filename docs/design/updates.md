# Updates

Last edited: 2026-12-05

A running board is updated with a package, flashed by the recovery system.
There is no going back to the old version: a new version may have changed the
database, and the old one would then have to read it. The old system is only
needed to finish an update that lost power, and recovery does that with one
copy of each partition.

The package is a plain tar, made by `scripts/mk-update.sh` from a finished
build (`scripts/mk-release.sh` makes one beside the bundle):

| Member | Content |
|---|---|
| `manifest` | `board=` and `version=` lines |
| `SHA256SUMS` | one line per image |
| `recovery.img`, `boot.img`, `rootfs.img`, `oem.img` | all four by default, 47 MB; `--only oem` packs the app alone |

```bash
scripts/mk-update.sh                           # all four, for the board that was built
scripts/mk-update.sh --only "boot rootfs oem"  # without recovery
scripts/mk-update.sh --only oem                # the app alone
```

The board's name comes from the `board.json` the build put in the rootfs,
which is the file the board compares the package with, and the version from
`scripts/version.sh`; `--slug` and `--version` say otherwise. The file goes to
`output/release/` in the SDK.

Never `uboot`: losing power while it is written leaves a board that cannot
boot at all. Never `userdata`: it holds the configuration and the package
itself.

A package carries `recovery.img` too unless `--only` leaves it out. Recovery
cannot rewrite itself, so `ms-update` handles it from the main system, before
any mark is set: it reads the partition, and only if that differs from the
image does it write and read back. Most updates therefore leave it alone. A
power loss during the write costs nothing: the board boots as before. A file,
`/userdata/update/recovery-pending`, stays behind in that case, and while it
is there a package without `recovery.img` is refused: a mark with a broken
recovery would leave nothing to boot. Any package that carries it, which
every release package does, repairs the partition and goes on.

How an update runs:

1. The package is uploaded with `PUT /api/update`. The agent stores it as
   `/userdata/update/incoming.tar` and runs `ms-update`.
2. `update/ms-update` checks that the board has `misc` and `recovery`, that
   the manifest names this board (`name` in the board file), that every
   member is one of the four images and that the checksums match. It then
   moves the package to `update.tar`, clears the count of bad boots, writes
   `boot-recovery` 16 KB into `misc` and the board reboots. A package it
   turns down is removed and the reason goes back to the caller.
3. U-Boot sees the mark and boots `recovery` instead of `boot`.
4. `update/recovery.sh` checks the package again before erasing anything,
   then erases and writes each partition, streaming the image out of the tar.
   It leaves one line in `/userdata/update/result` (`ok: boot rootfs oem` or
   `failed: ...`) and a log beside it, clears the mark last and reboots.
5. `S99motionsense` removes any package still in `/userdata/update` at boot.

If power is lost on the way the mark is still there, so the next boot enters
recovery again and flashes from the start. A write that fails is tried three
times; a power loss does not count as a try.

The LED shows where recovery is: fast blinking while it writes, slow
blinking for five seconds after a success, steady for five seconds after a
failure.

The agent never deletes a file. Removing a refused or half-uploaded package
is `ms-update`'s job (`--discard` for the second), and cleaning up at boot is
the start script's.

The recovery script gets into the image through `RK_RECOVERY_LUNCH_SCRIPT`,
a hook added to `build.sh`: the board config names a file in its own
directory, here a symlink to `update/recovery.sh`. `RK_MISC` is
`blank-misc.img`, an empty mark; left unset it defaults to
`recovery-misc.img`, which sends the first boot into recovery with
`--wipe_all`.

Tried on the board:

- A complete update through the API; files put in `rootfs` and `oem`
  beforehand were gone afterwards.
- Packages for another board, with `uboot.img`, with a wrong checksum and
  without a manifest are refused, from a shell and through the API.
- A package damaged after it was accepted: recovery reports it and the old
  system boots untouched.
- Power pulled while `rootfs` was being written: after power returned the
  flash started over and finished.
- A package with a changed `recovery.img`: the partition read back as the
  new image, and the new recovery then flashed the rest. With an unchanged
  one the partition was left alone.
- `recovery` erased with `recovery-pending` in place, as after a power loss
  while it was written: the board booted, refused a package without
  `recovery.img`, and a default package repaired it and updated.

Not covered:

- **Anyone who can reach the agent can flash the board.** There is no
  authentication and packages are not signed. Until the agent has a login,
  this is for trusted networks only.
- A write that fails and the three tries were never seen: there is no way to
  make a good flash fail.
- What is written is not read back; only the package is checked.
- A new system that is flashed completely and still does not boot needs a
  reflash over USB.
- NAND only. The Ultra is eMMC: its table needs `misc` and `recovery`, the
  scripts need a branch that writes block devices, and it needs its own
  board file. Today it shares the Pro Max's, name included.
- No page yet. The `version` in `/api/status` tells whether an update took;
  the result file and the log are for looking at over adb.

This is what was built here. How updating through the SDK's recovery works,
on any board, is in [the post on updates](../blog/recovery-updates.md).
