# Notes for coding agents

English | [简体中文](AGENTS_cn.md)

Last edited: 2026-12-20

Rules for an AI agent working in this repository, and where to look things
up. It holds rules and pointers only: what is known about MotionSense is in
[`docs/`](docs/README.md). `CLAUDE.md` imports this file, so every tool reads
the same text. The skills are kept once too, in `.claude/skills/`:
`.agents/skills`, where Codex looks for them, is a link to that folder.

## Where you are

- MotionSense is the application of a Luckfox SDK fork and sits in it as a
  submodule, at `project/app/motionsense`. Images are built from the SDK's
  root. The SDK has an `AGENTS.md` of its own, on its pull requests, the
  devcontainer and adb.
- Two programs: the C daemon in `src/` and the Go agent in `agent/`, with the
  front end in `agent/web`. The [README](README.md) says how they fit.
- What is installed on the board as it is, scripts and their configuration,
  is in `onboard/`. What runs on the computer is in `scripts/`, except `ms`,
  the day-to-day commands, which stays at the top. What is asked of
  buildroot is declared in `buildroot/`.
- [`docs/README.md`](docs/README.md) says which folder holds what. Read
  [`docs/devnotes/`](docs/devnotes/README.md) before debugging something
  strange, and [`docs/manual/`](docs/manual/README.md) before building,
  flashing or updating a board.

## What you learn goes into the repository

What you find out, how you tested it and what was decided are written into
the documents, in the same change or the next. Do not keep them in a memory
or in notes of your own: the owner works with other people, and their agents
see the repository and nothing else.

- A bug that cost time: a row in `docs/devnotes/`.
- How it was found, or how a thing is tested: a post in `docs/blog/`.
- What the product must do: `docs/requirements/`. How the whole is divided
  into parts: `docs/architecture/`.
- How a part of ours works: `docs/design/`. What to type: `docs/manual/`.
- A decision or a plan: `docs/roadmap/`.
- If nothing fits, ask where it goes.

Keep in a memory of your own only what belongs to the person you work with:
the language they want answers in, which machines are theirs.

The repositories are public. Leave out host names, network names, addresses
on somebody's network, serial numbers, the models of people's own devices,
and the names of people and places. What the image itself fixes, such as the
board's address on the USB network, is not private.

## Documents

- Every document is a pair: one file in English and, beside it, the same
  name ending in `_cn` in Simplified Chinese, as `README.md` has
  `README_cn.md`. Edit both in the same change and set both date lines to
  today.
- Each copy links to the other under its title, in the form the README at
  the top has. The check prints the line when it is missing.
- English is hard-wrapped like the files around it. Chinese paragraphs are
  not wrapped.
- A link is relative to the file it is in. When a file is renamed, moved or
  deleted, search for its path and for its bare name, and move its pair too.
- Files in `docs/devnotes/` hold table rows and nothing else.
- A folder's README lists every document of the folder under its "Index"
  heading, with a line on what it holds. A new document gets its line in the
  same change, in both languages.
- Under its title a document under `docs/` has one line that leads back to
  the indexes above it: for a document in `docs/design/`, links named `docs`
  and `design` to the READMEs of those folders. The check prints the exact
  line when it is missing.
- A document carries no byline. Who wrote what is in the history.
- The acknowledgements at the end of the README are the owner's. No rule
  here and no check applies to them, the rule on names included, and only
  the owner changes them.
- Before committing, run
  `python3 -I -B .claude/skills/path-references/scripts/check.py` and fix
  what it reports. The skill beside it explains each check.

### Posts in `docs/blog/`

- A post hands a job to someone who has the SDK: the method, what the SDK
  requires and where in its source that is, the traps, the checks, and what
  was not verified.
- After the opening it says what it was done on, the board, its storage and
  the SDK's version, and what it was not tried on.
- At each step it names the files the step involves, in this repository or
  in the SDK fork, and shows their code. Length is not a concern.
- A block introduced by a line that begins "From" and the file's path in
  backticks quotes that file: each of its lines is a line of the file, and
  `...` alone on a line stands for what is left out. The check compares.
- It ends with a table of every piece: where it is, and what in it is this
  product's own and a reader would change.
- Point at upstream source by path and by the name of the function or macro,
  not by line number. Check that each link opens.
- Do not name other projects.
- Under the date, say that an AI model wrote the post and whether a person
  has reviewed it, without the model's version. The posts already there show
  the form. This is the one byline there is.

## Code

- Comments: in English, one short line at most, saying what the code cannot
  show. No reasons at length and no history: how a thing was worked out is
  a post in `docs/blog/`. When you change lines that carry a long comment,
  shorten it.
- The Go agent never deletes a file, and never truncates one it did not
  write. What has to be removed is removed by a script on the board or by
  the daemon: see [updates.md](docs/design/updates.md).
- The Go agent is built without cgo.
- The PC simulator, `vendor/pcsim` with `scripts/pcsim.sh`, exists so that
  the front end can be worked on without a board: the real daemon and the
  real agent, producing data in the board's format. It imitates the flow,
  not the board. Turn down an addition that only makes it more like one.

## Changes

- Work on a branch and open a pull request. One subject to a pull request.
- Pull requests are merged by squash: it is the only method this
  repository's settings allow.
- Do not push to `main`. A ruleset refuses it, here and on the SDK fork:
  `main` changes through a merged pull request and in no other way.
- Do not merge unless the person you work for says so.
- In the description, say what changed and what was checked, with the
  result. If something was not run, say that.
- A pull request based on another one's branch needs two steps. Before the
  first is merged and its branch deleted, point the second at `main`: a
  deleted base closes it. After the squash the second conflicts with `main`
  although it contains it: check that `main`'s tree equals the commit the
  second was built on, then `git merge -s ours origin/main`.
- After a merge here, the SDK's pointer to this repository is moved by a
  pull request there.
- [`CONTRIBUTING.md`](CONTRIBUTING.md) gives these rules in short for a
  person, and says nothing that a new version would change. When a rule
  here changes, it changes there in the same pull request.

## Issues

- An issue is for something still to be done or settled. What is already
  known goes into the documents, and the issue links to it.
- Issues are filed in this repository, also for the SDK fork, which has none.
- The title is `[area] component: subject`.
  - The area is `hardware`, `software` or `docs`.
  - The component is the part concerned, in the repository's own words:
    `baseboard`, `enclosure`, `bringup`; `daemon`, `agent`, `web`, `update`,
    `image`, `build`.
  - The subject says what is wrong or missing, not what to do about it.
  - For example: `[hardware] baseboard: VIN reads 0.3 to 0.4 V above the
    expected value`.
- The body says what was seen, with its numbers; what is known, with a link
  to where it is written; and what would settle it.
- One subject to an issue, in English. What is left out of a public
  repository is left out here too.
