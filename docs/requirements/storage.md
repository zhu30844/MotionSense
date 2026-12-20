# Storage

English | [简体中文](storage_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `STO`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## STO-1: Storage where the image says

**Definition.** Recordings, configuration and logs go to removable storage
whose place the image states, so an SD card and a USB drive are the same to
the programs.

**Description.** The place is `storage.root` in the board file,
`/mnt/sdcard` when the key is missing. `DCIM/` and `MotionSense/` are
created under it.

**Notes.** Written in [board-file.md](../design/board-file.md).

## STO-2: An ext4 card is enough

**Definition.** An ext4 card without the `orphan_file` feature is enough:
the board asks for no other preparation.

**Description.** The board's 5.10 kernel cannot mount a file system with
that feature read-write, and e2fsprogs 1.47 and later turn it on by default;
the README has the commands. A card may not answer at the first probe, so
the device tree lets the kernel try again. Measured on a 119 GiB card: 19
MB/s written in sequence, far more than recording needs.

**Notes.** Written in [sd-card.md](../design/sd-card.md),
[README](../../README.md#usage).

## STO-3: A tree of another version is set aside

**Definition.** A recording tree of another version is set aside whole: it
is not converted, and cleanup never deletes it.

**Description.** The tree has one version number. A recorder that finds
another one renames `DCIM` to `DCIM-v<number>` and starts an empty tree: one
rename, which a power loss cannot leave half done. The old footage is still
ordinary HLS. The status page says how much room old versions hold and
offers to format the card; a script on the board does the formatting, and
the agent only asks for it.

**Notes.** Written in [events.md](../design/events.md#versions).

## STO-4: Nothing secret on the card

**Definition.** The card holds recordings and nothing secret: settings and
secrets are kept on the board.

**Description.** The card is neither secret nor trusted: whoever holds it
can read everything on it, and what is on it may have been changed. The
secrets are the password's hash, the sessions and, later, Wi-Fi credentials.
They are kept in `/userdata`, and the settings move there too.

**Notes.** Written in [events.md](../design/events.md#where-things-live),
[milestones.md](../roadmap/milestones.md#recording). Today `config.json` is
on the card.

## STO-5: A factory reset, by a button

**Definition.** Holding a button on a running board erases the settings and
secrets.

**Description.** It is done by recovery, because the running system cannot
format what it has mounted. It is also the answer to a forgotten password.
The BOOT button serves: the kernel reports it as a key while the system
runs. Held while power is applied it puts the chip in Maskrom mode instead,
so the gesture is a long press on a running board.

**Notes.** Written in [events.md](../design/events.md#where-things-live),
[DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md). In the
enclosure the BOOT button is reached through a pinhole.

## STO-6: The card plays on a computer

**Definition.** The footage on the card plays on a computer without the
board.

**Description.** The recordings are ordinary HLS, on a file system a
computer reads, and they are not encrypted. Encrypting them would need the
key on the board, so it would only stop someone who takes the card and
leaves the board.

**Notes.** Written in [events.md](../design/events.md#where-things-live).
