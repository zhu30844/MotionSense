# The front end

English | [简体中文](front-end_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `FE`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md). The front end is the
pages. It is being redone for 2.0, so every requirement here is marked as
being reworked.

## FE-1: The live page

**Definition.** A page plays the live picture in real time.

**Description.** The picture is H264 over WebRTC, played in a `<video>`
element. It is on the hand-written pages and on the Vue pages under `/v2/`.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#front-end),
[api.md](../web/api.md#endpoints).

## FE-2: The calendar

**Definition.** A calendar shows which days have footage, and how much
activity each had.

**Description.** A day's colour says how much activity it had: the number of
events in the day, or the time they cover. Which of the two is shown is the
page's choice.

**Notes.** Written in [README](../../README.md#screenshots),
[events.md](../design/events.md#summaries).

## FE-3: Playback of a day

**Definition.** A day plays as one recording, with every stretch of activity
marked on the seek bar.

**Description.** What a page shows is in its address, so a day can be
bookmarked: `/#/playback/2026-11-22`.

**Notes.** Written in [README](../../README.md#what-it-is-for),
[api.md](../web/api.md#pages). Going to a time of day is not possible with
the recordings as they are built today. See
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#limitations).

## FE-4: The status page

**Definition.** A page shows the board's state.

**Description.** The values are those of BE-2. The page formats them: the
endpoint sends raw values.

**Notes.** Written in [README](../../README.md#features),
[api.md](../web/api.md#fields).

## FE-5: One application on Vue

**Definition.** The pages are one application on Vue and Vite, with every
function the hand-written pages have.

**Description.** Its routes are hash routes, since the agent serves files
and has no fallback to `index.html`. Until they replace the hand-written
pages, the Vue pages sit under `/v2/`.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#front-end),
[api.md](../web/api.md#pages).

## FE-6: The log page

**Definition.** A page shows the log, and with it safe mode and the count of
bad boots.

**Description.** None yet.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#front-end),
[supervision.md](../design/supervision.md). There is none yet. Safe mode and
the count of bad boots are those of RUN-4.

## FE-7: The update page

**Definition.** A page from which an update package is sent.

**Description.** None yet.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#updates),
[updates.md](../design/updates.md). There is none yet. The endpoint it is to
call exists: UPD-1. Today the result of an update is looked at over adb.

## FE-8: The settings page

**Definition.** A page on which the user changes the settings.

**Description.** None yet.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#boards),
[api.md](../web/api.md#endpoints). There is none yet, and it is not decided:
the documents speak of it as something to come. It is to call BE-6.

## FE-9: The pan-tilt head, from the live page

**Definition.** The pan-tilt head is operated from the live page.

**Description.** The head carries the camera, and has two servos: one pans
and one tilts.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#decided),
[DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md). Not built.
It calls BE-7.

## FE-10: Temperature and humidity on the timeline

**Definition.** The recorded temperature and humidity are shown on the
playback timeline.

**Description.** None yet.

**Notes.** Written in [decisions.md](../roadmap/decisions.md#decided),
[milestones.md](../roadmap/milestones.md#the-baseboard). Not built. The
readings come from BE-9.
