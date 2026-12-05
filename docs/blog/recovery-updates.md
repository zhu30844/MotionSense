# Updating a NAND board through the SDK's recovery

English | [简体中文](recovery-updates_cn.md)

[docs](../README.md) / [blog](README.md)

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from work it did on this
project with its owner. Not reviewed by a person.

You have a board built from the Luckfox Pico SDK and want to update it over
the network: someone uploads a file, the board flashes itself and comes
back, and pulling the plug in the middle does no harm. This is the whole
path, from the uploaded bytes to the new system's first boot, with the order
that makes it safe and the reasons for the order.

Done on a Pico Pro Max: RV1106, 256 MB of SPI NAND, version 1.4 of the SDK.
The scripts erase and write NAND: a board with eMMC needs other commands in
their place, and nothing here was tried on one. Paths are in the SDK,
linked to
[LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico). It
builds on [the partitions post](partitions.md), which has the table and the
format of the message in `misc`.

## What this gives, and what it does not

It gives one thing: an update that either completes or is done again. A
flash interrupted at any point starts over at the next power-on.

It does not go back to the old version. A new system that was written
completely and still does not boot needs a cable and a PC. If you need the
old version back, you need two copies of the system and more flash than this
board has.

It does not update U-Boot or the loader. A power cut while those are written
leaves nothing that can run recovery.

## Method

Six rules, each from something that went wrong or nearly did.

1. **Check everything before erasing anything.** A bad package must leave
   the board as it was.
2. **Check twice, in two systems.** Once before accepting, so the person
   uploading hears why. Once again in recovery, because the file sat on
   flash in between.
3. **Clear the mark last.** The mark in `misc` is the only thing that makes
   a retry happen. It goes after the last byte is written.
4. **Never write what recovery needs in order to run.** Not the partition it
   runs from, not U-Boot.
5. **Count failures, not power cuts.** A limit on retries that counts every
   boot into recovery gives up after three power cuts, which are not
   failures.
6. **One program deletes.** If the uploader, the checker and the start-up
   script can each remove the package, sooner or later one removes it under
   another. Ours: the web server only writes and moves; the checking script
   removes what it refuses; the start-up script removes what is left over.

## What the SDK provides

**A recovery image.** It is switched on in the board configuration. Ours is
in the SDK fork, and these lines came with
[commit 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7).

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_ENABLE_RECOVERY=y
export RK_RECOVERY_KERNEL_DEFCONFIG_FRAGMENT="rv1106-recovery.config"
export RK_MISC=blank-misc.img
```

`build_recovery` in
[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh)
builds a kernel with that fragment and a busybox system that runs from RAM,
and packs them as `recovery.img`, 4 MB here. Because it runs from RAM, it
can erase any partition but its own.

**A place for your script.** The same function writes an init script into
that system whose `start` is one line, `sh /usr/bin/RkLunch.sh`, and copies
`project/scripts/RkLunch-recovery.sh` to that name. To run your own you have
to change which file is copied: there is no variable for it. We added one,
four lines in `build_recovery`, and it is one of our few edits to a vendor
file. It is
[commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141)
of the SDK fork.

From `project/build.sh`:

```sh
# RK_RECOVERY_LUNCH_SCRIPT: a board's own script, in its config directory
local lunch_script=$PROJECT_TOP_DIR/scripts/RkLunch-recovery.sh
if [ -n "$RK_RECOVERY_LUNCH_SCRIPT" ]; then
	lunch_script=$(dirname $(realpath $BOARD_CONFIG))/$RK_RECOVERY_LUNCH_SCRIPT
fi
cp -fL $lunch_script $RK_PROJECT_PATH_RAMDISK_TINY_ROOTFS/usr/bin/RkLunch.sh
```

The board configuration then names the script, and the file of that name
beside it is a symbolic link to the real one, which is in this repository as
[`onboard/update/recovery.sh`](../../onboard/update/recovery.sh). `cp -fL`
follows the link, so the image gets the file.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_RECOVERY_LUNCH_SCRIPT=motionsense-recovery.sh
```

**The tools.** Recovery's busybox has `flash_eraseall`, `nandwrite`, `tar`,
`sha256sum` and `reboot`, and `/dev/block/by-name/<partition>` links. That is
enough; nothing has to be added to the image.

**A way in.** U-Boot boots `recovery` when `misc` holds `boot-recovery`,
16 KB in. The SDK's own script for clearing it agrees on the offset and on
the tool. `build_recovery` generates it per storage type:

```sh
# emmc, spi_nor, sd_card
dd if=/dev/zero of=/dev/block/by-name/misc bs=32 count=1 seek=512
# spi_nand, slc_nand
flash_eraseall /dev/block/by-name/misc
```

512 blocks of 32 bytes is 16 KB. And on NAND the SDK erases the partition
and does not `dd` into it, which is the rule for everything below.

## The package

A plain tar:

| Member | Content |
|---|---|
| `manifest` | `board=` and `version=` lines |
| `SHA256SUMS` | One line for each image |
| `recovery.img`, `boot.img`, `rootfs.img`, `oem.img` | The partitions, as the build made them |

A tar, because recovery can stream one member out of it straight into a
partition. Nothing is unpacked: the package is 47 MB and there is neither
the flash nor the RAM to hold a second copy.

The board's name is in the manifest because images for another board flash
perfectly and do not boot. The name on the board comes from a file in the
read-only system, not from anything the package could bring.

The package is made on the build machine by
[`scripts/mk-update.sh`](../../scripts/mk-update.sh), from the images of a
finished build. It takes the board's name from the same file the board will
compare it with, as the build left it in the root filesystem.

From `scripts/mk-update.sh`:

```sh
board=$(ls "$SDK"/output/out/rootfs_*/etc/motionsense/board.json 2>/dev/null | head -n 1) || true
...
SLUG=$(sed -n 's/.*"name"[^"]*"\([^"]*\)".*/\1/p' "$board" | head -n 1)
```

Then it copies the images, writes the two small files and packs them. The
images are symbolic links in the build's output, hence `-L`.

From `scripts/mk-update.sh`:

```sh
for part in $PARTS; do
    case "$part" in boot|rootfs|oem|recovery) ;; *) die "$part is never updated" ;; esac
    [ -s "$IMG_DIR/$part.img" ] || die "$IMG_DIR/$part.img missing or empty: run ./build.sh first"
    # -L: rootfs.img and oem.img are symlinks to the variant for this flash
    cp -L "$IMG_DIR/$part.img" "$STAGE/"
    files+=("$part.img")
done
...
printf 'board=%s\nversion=%s\n' "$SLUG" "$VERSION" > "$STAGE/manifest"
(cd "$STAGE" && sha256sum "${files[@]}" > SHA256SUMS)
...
tar -C "$STAGE" --owner=0 --group=0 --numeric-owner -cf "$OUT" manifest SHA256SUMS "${files[@]}"
```

## The path

### 1. Upload

The web server takes the body of one `PUT` and writes it to a file in
`userdata`. It then runs the checking script and passes its verdict back:
202 if accepted, 422 with the reason as text if not, 409 if an update is
already under way. A size limit, and a deadline on the upload so that a
stalled client does not hold the lock for ever. After a 202 it reboots.

Here that is `updateHandler` in
[`agent/internal/server/update.go`](../../agent/internal/server/update.go),
a Go HTTP handler behind `PUT /api/update`. Any web server that can write a
request's body to a file and run a script will do. The limit and the
deadline are two constants.

From `agent/internal/server/update.go`:

```go
	// Larger than boot, rootfs and oem can hold together.
	updateMaxBytes = 100 << 20
	// Long enough for the response to reach the browser.
	rebootDelay = 2 * time.Second
	// A stalled upload must not hold the lock for good.
	uploadTimeout = 10 * time.Minute
```

They are applied where the body is copied to the file.

From `agent/internal/server/update.go`:

```go
	if err := http.NewResponseController(w).SetReadDeadline(time.Now().Add(uploadTimeout)); err != nil {
		log.Printf("update: no upload deadline: %v", err)
	}
	if _, err := io.Copy(f, http.MaxBytesReader(w, r.Body, updateMaxBytes)); err != nil {
		f.Close()
		return err
	}
```

The handler does not check the package and does not delete it. It runs the
checking script, and what the script prints on its standard error is the
body of the 422. When the upload itself fails, it asks the same script to
remove what was written.

From `agent/internal/server/update.go`:

```go
		// ms-update says why on stderr, in words meant for the user.
		var stderr bytes.Buffer
		cmd := exec.Command(msUpdate, "--no-reboot", pkg)
		cmd.Stderr = &stderr
		if err := cmd.Run(); err != nil {
			log.Printf("update: rejected: %s", bytes.TrimSpace(stderr.Bytes()))
			http.Error(w, string(bytes.TrimSpace(stderr.Bytes())), http.StatusUnprocessableEntity)
			return
		}
```

### 2. Check, in the running system

Before anything is changed:

- the board has `misc` and `recovery` partitions;
- the manifest names this board;
- every member is one of the four images, by exact name: a list of what is
  allowed, not of what is forbidden;
- every checksum matches.

A package that fails is removed and the reason returned.

All of it is one shell script,
[`onboard/update/ms-update`](../../onboard/update/ms-update), installed on
the board as `/oem/usr/bin/ms-update`. It runs with busybox `sh` and uses
nothing but `tar`, `sed`, `sha256sum` and the flash tools. Every refusal
goes through one function, which is also where the upload is removed.

From `onboard/update/ms-update`:

```sh
die() {
    echo "ms-update: $*" >&2
    [ "$src" = "$INCOMING" ] && rm -f "$INCOMING"
    exit 1
}
```

The board's name against the manifest's:

From `onboard/update/ms-update`:

```sh
have=$(sed -n 's/.*"name"[^"]*"\([^"]*\)".*/\1/p' "$BOARD_FILE" 2>/dev/null)
want=$(tar -xOf "$src" manifest 2>/dev/null | sed -n 's/^board=//p')
[ -n "$want" ] || die "not an update package: no manifest"
[ "$have" = "$want" ] || die "package is for $want, this board is ${have:-unnamed}"
```

And the members, by whole name, each with its checksum. The `case` is the
list of what is allowed; `uboot.img` falls into its last line.

From `onboard/update/ms-update`:

```sh
while read -r sum file; do
    part=${file%.img}
    case "$part" in
        boot|rootfs|oem) rest=y ;;
        recovery) new_recovery=$sum ;;
        *) die "package carries $file, which is never updated" ;;
    esac
    [ -n "$(mtd_of "$part")" ] || die "this board has no $part partition"
    [ "$(tar -xOf "$src" "$file" 2>/dev/null | sha256sum | cut -d' ' -f1)" = "$sum" ] \
        || die "$file is damaged"
    found=y
done < /tmp/ms-update.sums
```

### 3. Recovery's own partition

If the package carries `recovery.img`, it is handled here, by the running
system, **before any mark is set**. It is the next part of the same script.

From `onboard/update/ms-update`:

```sh
if [ -n "$new_recovery" ]; then
    rec=/dev/$(mtd_of recovery)
    size=$(tar -tvf "$src" recovery.img | awk '{print $3}')
    on_flash() { nanddump -q -l "$size" "$rec" 2>/dev/null | sha256sum | cut -d' ' -f1; }
    if [ "$(on_flash)" = "$new_recovery" ]; then
        echo "ms-update: recovery is current"
    else
        mkdir -p "$DIR" && touch "$PENDING" && sync || die "cannot write to $DIR"
        flash_eraseall "$rec" > /dev/null 2>&1 || die "cannot erase recovery"
        tar -xOf "$src" recovery.img | nandwrite -p "$rec" - > /dev/null || die "cannot write recovery"
        [ "$(on_flash)" = "$new_recovery" ] || die "recovery does not read back as written"
        echo "ms-update: recovery written"
    fi
    rm -f "$PENDING"
    sync
    ...
fi
# A mark with a half-written recovery would leave nothing to boot.
[ -e "$PENDING" ] && die "recovery was not written completely: send a package that carries recovery"
```

It reads the partition first and writes only if it differs, so most updates
leave recovery alone. A power cut during the write costs nothing at that
moment: no mark is set, and the board boots the system it was running.

But the board now has a broken recovery, and the flag says so. While the
flag exists, a package without `recovery.img` is refused. Without it, the
next update would set the mark and send U-Boot into a recovery that is not
there. Every package we release carries recovery, so any of them repairs it.

### 4. Hand over

The package is moved to its final name. The count of bad boots is cleared:
our start-up script stops recording after several boots in a row that did
not last, and an update is a short boot that is not a failure. Then the mark.
This is the end of the script. The reboot is the caller's, or the script's
own when it is run by hand without `--no-reboot`.

From `onboard/update/ms-update`:

```sh
# S99motionsense's count of bad boots: an update is not one of them.
[ -d /userdata/motionsense ] && echo 0 > /userdata/motionsense/boot_count
mv "$src" "$PKG" 2>/dev/null || cp "$src" "$PKG" || {
    rm -f "$PKG"
    die "cannot store the package in $DIR"
}
sync

# U-Boot reads the mark 16 KB into misc; an erased misc boots normally.
bcb=/tmp/ms-update.bcb
{
    dd if=/dev/zero bs=1024 count=16
    printf 'boot-recovery'
    dd if=/dev/zero bs=1 count=2035
} > "$bcb" 2>/dev/null
flash_eraseall "/dev/$misc" > /dev/null 2>&1 || die "cannot erase misc"
nandwrite -p "/dev/$misc" "$bcb" > /dev/null || die "cannot write misc"
sync
```

### 5. Flash, in recovery

This is the script the hook put into the recovery image,
[`onboard/update/recovery.sh`](../../onboard/update/recovery.sh). Recovery's
init runs it at boot as `/usr/bin/RkLunch.sh`.

Check again, all of it, before erasing anything. The loop is the one of the
running system, with two differences: recovery's own image is passed over,
and a failure ends in `finish`, which clears the mark, and not in a retry.

From `onboard/update/recovery.sh`:

```sh
while read -r want file; do
    part=${file%.img}
    # Never uboot: a power loss while writing it leaves no way back here.
    case "$part" in
        boot|rootfs|oem) ;;
        # ms-update wrote it before setting the mark.
        recovery) continue ;;
        *) finish "failed: package carries $file" ;;
    esac
    [ -e "$BY_NAME/$part" ] || finish "failed: no $part partition"
    [ "$(sum_of "$file")" = "$want" ] || finish "failed: $file is damaged"
    parts="$parts $part"
done < /tmp/sums
```

Then, for each image:

From `onboard/update/recovery.sh`:

```sh
for part in $parts; do
    dev=$(realpath "$BY_NAME/$part")
    say "writing $part to $dev"
    flash_eraseall "$dev" || retry "erasing $part failed"
    tar -xOf "$PKG" "$part.img" | nandwrite -p "$dev" || retry "writing $part failed"
done
```

`retry` adds one to a count kept in a file and reboots with the mark still
set; at three it gives up. A power cut does not pass through `retry`, so it
is not counted, and the flash simply starts over.

From `onboard/update/recovery.sh`:

```sh
retry() {
    n=$(cat "$TRIES" 2>/dev/null)
    case "$n" in ''|*[!0-9]*) n=0 ;; esac
    n=$((n + 1))
    [ "$n" -lt "$MAX_TRIES" ] || finish "failed: $1, gave up after $MAX_TRIES tries"
    echo "$n" > "$TRIES"
    say "$1; try $n of $MAX_TRIES failed, will retry"
    sync
    reboot
    exit 1
}
```

### 6. Finish

In this order, for a success and for a failure that is final:

1. write one line to a result file: `ok: boot rootfs oem`, or
   `failed: ...`;
2. erase `misc`;
3. remove the package;
4. `sync`;
5. show the outcome on the LED for five seconds;
6. reboot.

The outcome is shown after everything is settled, so losing power while
someone is looking at the LED changes nothing.

From `onboard/update/recovery.sh`:

```sh
finish() {
    say "$1"
    [ -d "$DIR" ] && echo "$1" > "$RESULT"
    rm -f "$TRIES"
    flash_eraseall "$BY_NAME/misc" || say "could not erase misc"
    rm -f "$PKG"
    sync
    # Everything is settled by now, so losing power during the show is harmless.
    case "$1" in
        ok*) led_blink "$BLINK_SLOW_US" ;;
        *)   led_steady ;;
    esac
    sleep "$SHOW_S"
    reboot
    exit 0
}
```

One thing is left to the new system. A package still in `userdata` when the
main system boots was either never marked or is already flashed, and the
start-up script removes it. That script,
[`onboard/S99motionsense`](../../onboard/S99motionsense), is the third and
last place that deletes.

From `onboard/S99motionsense`:

```sh
    # A package still here at boot was never marked, or is already flashed.
    rm -f /userdata/update/update.tar /userdata/update/incoming.tar
```

## What a power cut does, at each point

| Power is lost | The board then |
|---|---|
| During the upload | Boots as before; the partial file is removed at start-up |
| While recovery's partition is written | Boots as before; refuses packages without recovery until one repairs it |
| After the mark is set, before recovery runs | Enters recovery and flashes |
| While a partition is written | Enters recovery and flashes from the start |
| After the last write, before the mark is cleared | Enters recovery and flashes again, to the same result |
| After the mark is cleared | Boots the new system |

There is no row in which the board is left with nothing to boot. That is the
test of the design: write this table for yours and look for the row.

Only the fourth row was tried by pulling the plug. The second was staged, by
erasing recovery and leaving the flag. The rest follow from the order and
were not tried.

## Telling someone what is happening

A board with no screen has one LED.

| Recovery is | LED |
|---|---|
| Writing | Fast blink, 10 a second |
| Done | Slow blink for 5 s |
| Failed | Steady for 5 s |

For looking at afterwards there is a log in `userdata`, one line for each
step with the time since boot. Each line is followed by `sync`. Without it,
the log of a flash that lost power is exactly the part that was never
written to flash.

Both are a few lines of the recovery script. The LED is the one the kernel
calls `work`; the blinking is a loop in the background, stopped by killing
it.

From `onboard/update/recovery.sh`:

```sh
# Synced, so the log still says how far it got after a power loss.
say() {
    echo "recovery: $*"
    [ -d "$DIR" ] && echo "$(cut -d' ' -f1 /proc/uptime) $*" >> "$LOG" && sync
}
```

From `onboard/update/recovery.sh`:

```sh
# $1 = microseconds on, and the same off
led_blink() {
    led_steady
    [ -d "$LED" ] || return 0
    while :; do
        echo 0 > "$LED/brightness"; usleep "$1"
        echo 1 > "$LED/brightness"; usleep "$1"
    done &
    blinker=$!
}
```

## Traps

- **`dd` on NAND.** It does not erase, and it does not skip bad blocks. Use
  `flash_eraseall` and `nandwrite -p`; read back with `nanddump`.
- **The default `misc` image.** Enable recovery without `RK_MISC` and the
  first boot enters recovery with `--wipe_all`. See the partitions post.
- **A retry limit that counts boots.** Ours did at first. Three power cuts
  in a row and it gave up on a good package.
- **Matching names by a part of them.** Ours first accepted any member whose
  name contained an allowed one. Compare whole names against the list of
  what is allowed.
- **Deleting on a failed copy and nowhere else.** A copy that fails half way
  leaves half a package. Remove it at every exit that refuses.
- **Many short boots look like a boot loop.** If something counts bad boots,
  an update must reset the count, and so must your testing.
- **What recovery writes is not read back.** Only the package is checked.
  A write that the flash reports as good and is not would go unnoticed; we
  check the read-back only for recovery's own partition.

## Checks

- A whole update through the upload: files put in `rootfs` and `oem`
  beforehand are gone afterwards.
- Packages for another board, with a `uboot.img`, with a wrong checksum, and
  without a manifest: each refused with its reason.
- A package damaged after it was accepted: recovery reports it and the old
  system boots untouched.
- Power pulled while `rootfs` is being written, twice: both times the flash
  starts over and finishes, and the log shows both rounds.
- A package with a changed recovery: the partition reads back as the new
  image, and the new recovery then flashes the rest.
- Recovery's partition erased with the flag in place: the board boots,
  refuses a package without recovery, and a full package repairs it.

All six were done. Not done, and worth knowing before you rely on this:

- A write that fails. There is no way to make a good flash fail, so the
  three tries have never run.
- The upload's deadline.
- **Who may update.** Anyone who can reach the web server can flash the
  board, and packages are not signed. Until there is a login, this is for a
  network you trust.
- eMMC. The scripts erase and write NAND; a board with eMMC needs `dd` to
  block devices in their place, and nothing here was tried on one.

## Where each piece is

A whole implementation, in this repository and in
[the SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) it is built in.
The last column is what in each piece is this product's own and would be
yours to change.

| Piece | Where | This product's own |
|---|---|---|
| The partitions the update needs: `misc`, `recovery`, a `userdata` that holds the package | SDK fork, [commit 1a07cfff0](https://github.com/zhu30844/luckfox-pico-sdk/commit/1a07cfff0); see [the partitions post](partitions.md) | The sizes |
| The recovery image and an empty `misc` | SDK fork, the board configuration, [commit 97cc5f9c7](https://github.com/zhu30844/luckfox-pico-sdk/commit/97cc5f9c7) | Nothing in the three lines |
| A board's own script in recovery | SDK fork, `build_recovery` in `project/build.sh`, [commit 7b4590141](https://github.com/zhu30844/luckfox-pico-sdk/commit/7b4590141) | Nothing: any board can set the variable |
| Making the package | [`scripts/mk-update.sh`](../../scripts/mk-update.sh) | Where the board's name is read from, and the package's file name |
| Taking the upload | [`agent/internal/server/update.go`](../../agent/internal/server/update.go) | All of it is this agent's; the size limit and the deadline are what to keep |
| Checking, writing recovery, setting the mark | [`onboard/update/ms-update`](../../onboard/update/ms-update) | The board file's path, and the line that clears the count of bad boots |
| Flashing, and the LED | [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) | The LED's name |
| Removing what is left over at boot | `boot_ok` in [`onboard/S99motionsense`](../../onboard/S99motionsense) | The rest of that script |
| Installing the two scripts | [`Makefile`](../../Makefile), and the symbolic link beside the board configuration | The paths |

About 400 lines in all, most of them the four files in this repository.
