# Updates

English | [简体中文](updates_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `UPD`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## UPD-1: Updated with one package

**Definition.** A running board is updated by sending it one package over
HTTP.

**Description.** The package is a plain tar: a manifest, checksums and up to
four images. It goes to `PUT /api/update` as the body. The board answers,
reboots, and its recovery system writes the images.

**Notes.** Written in [updates.md](../design/updates.md),
[api.md](../web/api.md#endpoints).

## UPD-2: An update outlasts a power loss

**Definition.** A power loss at any point of an update leaves a board that
boots and finishes the update.

**Description.** The mark that sends the board into recovery is cleared
last, so a flash that lost power starts over. The boot loader is never
written. Recovery itself is rewritten from the running system, before any
mark is set.

**Notes.** Written in [updates.md](../design/updates.md). Tried by pulling
power while the root file system was being written. Not covered: a new
system that is flashed completely and still does not boot needs a reflash
over USB.

## UPD-3: A wrong package is refused

**Definition.** A package for another board, one that is damaged and one
that carries a part that must not be written are refused before anything is
erased.

**Description.** A package is checked twice: by the running system before
the reboot, and by recovery before it erases. One that is turned down is
removed, and the reason goes back to whoever sent it.

**Notes.** Written in [updates.md](../design/updates.md). Packages are not
signed.

## UPD-4: The version can be seen

**Definition.** The board says which version it runs, so that it can be seen
whether an update took.

**Description.** It is in `/api/status` and on the status page.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#updates),
[updates.md](../design/updates.md).

## UPD-5: A partition table made for updating

**Definition.** The partition table that updating needs is in place before
2.0 ships, so that no later version asks for a reflash on its account.

**Description.** It has `misc`, `recovery` and a `userdata` large enough for
the largest possible package.

**Notes.** Written in [partitions.md](../design/partitions.md),
[milestones.md](../roadmap/milestones.md#updates).

## UPD-6: No update without a login

**Definition.** Nobody updates the board without logging in.

**Description.** None yet.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#updates),
[updates.md](../design/updates.md). Today anyone who can reach the agent can
flash the board. It rests on BE-8.
