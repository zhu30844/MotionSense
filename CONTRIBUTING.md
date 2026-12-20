# Contributing to MotionSense

English | [简体中文](CONTRIBUTING_cn.md)

Last edited: 2026-12-20

How to propose a change and how to report something. Most of the rules are
those [`AGENTS.md`](AGENTS.md) gives to AI agents, which hold for people as
well; a few are said to people only. This page is the short form for a
person, and that file has the rest.

## Before you start

- MotionSense is a learning project. The README says
  [what it is not](README.md#scope).
- [`docs/README.md`](docs/README.md) says which folder holds what.
- The board configuration, the device tree and the devcontainer are in the
  [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk), which has this
  repository in it as a submodule. A change to those is a pull request
  there.

## Proposing a change

- Work on a branch, in a fork of your own if you cannot push here, and open
  a pull request. `main` takes no push: a ruleset refuses it.
- One subject to a pull request.
- In the description, say what changed and what was checked, with the
  result. If something was not run, for want of a board for example, say
  that.
- Pull requests are merged by squash, by the owner.
- What you found out on the way is part of the change, and goes into the
  documents in the same pull request or the next. A bug that cost time is a
  row in `docs/devnotes/`, and so is what does not merit a post of its own
  but a developer has to know. What the product must do is in
  `docs/requirements/`, and how the whole is divided into parts in
  `docs/architecture/`. How a part of ours works is in `docs/design/`; what
  to type is in `docs/manual/`.
- A trap in the SDK is written up as a post in `docs/blog/`, where it helps
  other people. The story of how a thing was worked out, and what it took,
  is always there: a comment only describes the code.

## Reporting something

An issue is for something still to be done or settled, and gives those who
work on it, AI agents among them, a place to discuss it. What the discussion
settles goes into the documents, and the issue links to it. Issues are filed
in this repository, also for the SDK fork, which has none.

- Look in [`docs/devnotes/`](docs/devnotes/README.md) first: bugs are listed
  there by symptom, and some present as something else.
- The title is `[area] component: subject`. The area is `hardware`,
  `software` or `docs`. The component is the part concerned: `baseboard`,
  `enclosure`, `bringup`; `daemon`, `agent`, `web`, `update`, `image`,
  `build`. The subject says what is wrong or missing, not what to do about
  it. For example: `[hardware] baseboard: VIN reads 0.3 to 0.4 V above the
  expected value`.
- The body says what was seen, with its numbers; what is known, with a link
  to where it is written; and what would settle it.
- One subject to an issue, in English.

## Building and trying it

The program is built inside the SDK fork, in its devcontainer. What to type
is in [`docs/manual/`](docs/manual/README.md):
[from the clone to a flashed board](docs/manual/build-and-flash.md),
[the two programs without the image](docs/manual/build-the-app.md) and
[pushing to a board that is running](docs/manual/push-to-a-board.md).

Without a board, `./ms sim` runs the simulator and the web dev server
together: the real daemon and the real agent, producing data in the board's
format. It exists so that the front end can be worked on without a board.

Before opening the pull request, run what applies to the change:

```bash
# Documents: paths, links, anchors, the language pairs, the indexes
python3 -I -B .claude/skills/path-references/scripts/check.py

# The Go agent's tests
(cd agent && CGO_ENABLED=0 go test ./...)
```

## Documents

- Every document is a pair: one file in English and, beside it, the same
  name ending in `_cn` in Simplified Chinese. Edit both in the same change
  and set both date lines to today.
- A new document gets its line in the index of its folder's README, in both
  languages.
- The check above reports a pair that is out of step, a link that leads
  nowhere and a document missing from its index.
  [`AGENTS.md`](AGENTS.md#documents) has the rules in full.

## Code

- Comments: in English only, one short line at most, saying what the code
  cannot show.
- The Go agent is built without cgo. It never deletes a file, and never
  truncates one it did not write: see
  [updates.md](docs/design/updates.md).
- The simulator imitates the flow, not the board. An addition that only
  makes it more like a board is turned down.

## Using AI

- Code may be written entirely by an AI agent. As the one who submits it,
  make sure that you understand it and can explain it. You answer for it.
- An AI agent reads `AGENTS.md` by itself.
- A post in `docs/blog/` that a model wrote says so under its date.
- A model likes to tell a story in a comment. Send that urge to
  `docs/blog/`: the story becomes a post, and the comment stays one line.

## Privacy

The repositories are public. Leave out host names, network names, addresses
on somebody's network, serial numbers, the models of people's own devices,
and the names of people and places: in code, in documents, in issues and in
pull requests. What the image itself fixes, such as the board's address on
the USB network, is not private.

The acknowledgements at the end of the README are outside this rule and
every other: they are the owner's, and only the owner changes them.

## Licence

A contribution is offered under the licence of the part it goes into: the
MIT licence for the software, see [LICENSE](LICENSE), and the CERN Open
Hardware Licence Version 2 - Permissive for the designs in `hardware/`, see
[hardware/LICENSE](hardware/LICENSE).

What is someone else's is named as such in the pull request and gets its row
in [docs/third-party/components.md](docs/third-party/components.md), which
lists everything in the tree that neither licence covers.
