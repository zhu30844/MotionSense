# The back end

English | [简体中文](back-end_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `BE`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md). The back end is what the
agent serves the pages. It is being redone for 2.0, so every requirement
here is marked as being reworked.

## BE-1: The live picture, for four viewers

**Definition.** The live picture is served to up to four viewers at once.

**Description.** A viewer starts with one exchange: the browser's offer goes
to `POST /api/stream`, and the answer comes back with every address the
board can be reached at. The picture then goes from the agent to the browser
over UDP, not through the HTTP server. A fifth viewer gets 503. The live
picture is always in real time, whatever rate the recording is at.

**Notes.** Written in [api.md](../web/api.md#endpoints),
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#timeline-model).

## BE-2: The board's state

**Definition.** The board reports its own state: version, uptime, memory,
processor use, temperature and the last day with footage.

**Description.** It is `GET /api/status`. What the board cannot tell is
`null`. The load average is left out: it reads about 10 on a board that does
nothing.

**Notes.** Written in [api.md](../web/api.md#fields),
[api.md](../web/api.md#not-shown). An older set of formatted fields is still
sent beside these, for the hand-written pages: see BE-5.

## BE-3: Days and what they hold

**Definition.** The board says which days have footage, and for one day its
segments and where the activity is.

**Description.** They are `GET /api/recordings/calendar` and `GET
/api/recordings/{date}`. The recordings themselves are files under
`/media/`. Measured on a Pro Max with today's databases: the calendar takes
8 ms, and a whole day with 3,400 marks about 135 ms.

**Notes.** Written in [api.md](../web/api.md#routes),
[events.md](../design/events.md#summaries).

## BE-4: Three kinds of address

**Definition.** Pages, endpoints and recordings are three kinds of address
that cannot collide.

**Description.** `/api/` holds the endpoints, `/media/` the recordings, and
anything else is a page.

**Notes.** Written in [api.md](../web/api.md#three-namespaces).

## BE-5: The rules for fields

**Definition.** Every endpoint follows the same rules for its fields.

**Description.** Names are in camelCase. Values are raw, with the unit in
the name. Dates are `YYYY-MM-DD` and times are RFC 3339. What the board
cannot tell is `null`.

**Notes.** Written in [api.md](../web/api.md#fields),
[milestones.md](../roadmap/milestones.md#front-end). Three things still
break them: the formatted fields in `/api/status`, the start of a recording
given as a time of day, and `state` in the calendar given as a number.

## BE-6: Settings, through an endpoint

**Definition.** The settings are read and replaced through an endpoint.

**Description.** `GET /api/config` reads them and `PUT /api/config` replaces
them.

**Notes.** Written in [api.md](../web/api.md#endpoints). There is none yet.
With it the agent becomes the writer of the settings, which are to be kept
on the board: STO-4.

## BE-7: An endpoint that moves the pan-tilt head

**Definition.** The pan-tilt head is moved through an endpoint.

**Description.** The servos are driven by PWM, and the pulses stop after
each move, so that a servo does not jitter at rest. A servo whose module has
failed gets no pulse.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#decided),
[DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md),
[modules.md](../design/modules.md#two-kinds-of-failure). There is none yet.
Code for the servo is in `agent/internal/peripheral`, and nothing uses it.
FE-9 calls this endpoint.

## BE-8: An authentication middleware

**Definition.** A request passes an authentication middleware before it
reaches a route.

**Description.** None yet.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#decided). There
is none yet. Which routes it guards and how a user logs in are not designed.
UPD-6 and ACC-1 rest on it.

## BE-9: Temperature and humidity are recorded

**Definition.** Temperature and humidity are recorded, and offered to the
pages.

**Description.** The agent reads the baseboard's sensor, an SHT40, and
stores the readings on the card. A reading that could not be taken is
missing from the record: nothing is filled in.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#decided),
[milestones.md](../roadmap/milestones.md#the-baseboard),
[modules.md](../design/modules.md#two-kinds-of-failure). Not built. FE-10
shows the readings.
