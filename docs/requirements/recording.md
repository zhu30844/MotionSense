# Recording

English | [简体中文](recording_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

The requirements of the group `REC`. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". Where each stands is in [index.md](index.md).

## REC-1: Records from power-up

**Definition.** A flashed board with a card and a camera records from
power-up, with nothing to install and nothing to configure.

**Description.** Both programs are in the image and are started at boot.
Each waits for the storage by itself, for as long as it takes. The recorder
then creates its directory, and writes the configuration with the defaults
if there is none.

**Notes.** Written in [README](../../README.md#usage),
[device-layout.md](../design/device-layout.md#starting-up).

## REC-2: A day is one recording

**Definition.** A day is one continuous recording: nothing between two
moments of activity is left out.

**Description.** A recorder that starts a clip when something moves loses
what happens between two clips, loses the beginning of each one, and leaves
many short files. Here the whole day is one stream, and a new day starts a
new playlist.

**Notes.** Written in
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#the-problem).

## REC-3: A low rate while still, the full rate while moving

**Definition.** While the scene is still it is recorded at a low rate and
plays back sped up; while something moves it is recorded at the full rate
and plays in real time.

**Description.** As shipped the low rate is 1 frame a second and the full
rate 30, so a still stretch plays 30 times faster than it happened. Both are
in the configuration, as `ivs.fps_low` and `ivs.fps_high`. A still hour
costs about a thirtieth of the storage of an hour of motion: nominally 60 MB
against 1.8 GB at the shipped bitrate, which are the encoder's targets and
not measured sizes.

**Notes.** Written in
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#timeline-model),
[README](../../README.md#what-it-is-for). The beginning of an action is
lost, up to about a second: detection takes time and no earlier frames are
kept. See
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#limitations).

## REC-4: An action is recorded whole

**Definition.** An action is recorded whole at the full rate: the rate goes
back only when nothing has moved for the merge gap.

**Description.** The merge gap is 5 seconds and can be changed. Motion
begins an event and the full rate; motion again within the gap continues
both; no motion for the gap ends both. Each event therefore ends with a few
seconds of stillness at the full rate, which shows what followed, and
someone standing still for an hour is not an event. Where an event ends and
when the rate changes are one decision.

**Notes.** Written in [events.md](../design/events.md#an-event),
[issue 78](https://github.com/zhu30844/MotionSense/issues/78). Today the
rate drops back on the first still frame, so an action is recorded in
pieces. The merge gap takes the place of `ivs.motion_debounce_ms`.

## REC-5: The time in the picture

**Definition.** The date and time are burned into the picture, recorded and
live.

**Description.** It is the local time. Its size, its margin and its corner
are in the configuration, as `osd.font_size`, `osd.margin` and
`osd.position`. It is the only time of day a recording carries for each
frame.

**Notes.** Written in [README](../../README.md#features),
[configuration.md](../design/configuration.md),
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#limitations).

## REC-6: Activity is stored as events

**Definition.** Each stretch of activity is stored as an event: an interval
with a kind, when it began and ended, and where it is in the recording.

**Description.** The only kind for now is motion. Times are UTC, in
milliseconds. Each event carries its own place in the recording, because
still stretches are compressed and a place on the seek bar is not a linear
function of the time of day. An event has room for a text of its own, for
what a later kind needs to say. Frame numbers and counts are not stored.
Midnight ends an event, and motion that goes on begins a new one.

**Notes.** Written in [events.md](../design/events.md#what-is-stored),
[events.md](../design/events.md#interruptions). Today a mark is stored about
once a second while there is motion, with no beginning, no end and no time
of day.

## REC-7: A power loss costs one segment

**Definition.** A power loss costs no more than the segment being written.

**Description.** A segment is one group of pictures, 60 frames as shipped: 2
seconds while something moves, and up to a minute of the real day while the
scene is still. The open segment is held in memory until it is cut.

**Notes.** Written in
[adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#segments-and-the-gop).

## REC-8: An open event is closed after a power loss

**Definition.** An event that was open when power was lost gets its end at
the next start.

**Description.** An event is written when it begins, without an end, and the
end is filled in when it ends. After a power loss the recorder fills in the
missing end with the point recording actually reached, which the playlist
gives.

**Notes.** Written in [events.md](../design/events.md#interruptions).

## REC-9: Recording outlasts a full card

**Definition.** Recording does not stop when the storage fills: below a set
amount of free space the oldest day is deleted.

**Description.** The amount is `storage.disk_free_min_mb`, 2 GB as shipped.
Free space is looked at every `storage.cleanup_every_ts` segments, 20 as
shipped. Footage goes by whole days.

**Notes.** Written in [README](../../README.md#requirements),
[configuration.md](../design/configuration.md).

## REC-10: Nothing is written without storage

**Definition.** With no storage mounted nothing is written anywhere, and
recording starts when the storage appears.

**Description.** The board file says where the storage is and that it may be
absent. A missing card must never send recordings to flash. The recorder
waits for as long as it takes, and the watchdog is not armed while it waits.

**Notes.** Written in [board-file.md](../design/board-file.md),
[device-layout.md](../design/device-layout.md#starting-up),
[supervision.md](../design/supervision.md).

## REC-11: One file of settings

**Definition.** What the user may change about recording, detection, the
timestamp and cleanup is in one file, and a board without the file records
with the defaults.

**Description.** The file is `config.json`. The recorder writes it with the
defaults when there is none, and reads it once at start. A missing key takes
its default. A value of the wrong type is ignored, with a warning in the
log. A file that is not valid JSON is left as it is, and the defaults are
used.

**Notes.** Written in [configuration.md](../design/configuration.md). Where
the file is kept is to change: STO-4.

## REC-12: Light alone does not trigger

**Definition.** A change of light alone does not switch the recording to the
full rate.

**Description.** None yet.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#features).
The milestones call it ambient light compensation, or an alternative.

## REC-13: A person is detected

**Definition.** A person in the picture is detected, on the NPU.

**Description.** None yet.

**Notes.** Written in [milestones.md](../roadmap/milestones.md#features),
[events.md](../design/events.md#an-event). A person is foreseen as one more
kind of event.
