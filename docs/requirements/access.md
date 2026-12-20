# Who may get in

English | [简体中文](access_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `ACC`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## ACC-1: A login

**Definition.** A login keeps out people on the network.

**Description.** It is not meant to keep out people who can touch the board:
they can pull the card or flash it again. The password's hash and the
sessions are kept on the board. A forgotten password is answered by STO-5.

**Notes.** Written in [events.md](../design/events.md#where-things-live),
[milestones.md](../roadmap/milestones.md#features),
[README](../../README.md#scope). Until then anyone who can reach the board
can watch, and can flash it; the README says to use it only on a network one
controls. It rests on BE-8.
