# The requirements in full

English | [简体中文](details_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

Every requirement in full, group by group. Each has four parts: a title, a
definition, a description and notes; a part with nothing to say reads "None
yet". The notes say first where the requirement was written, then what is
not built, not tried or not settled. Where each stands is in
[index.md](index.md).

## Who it is for

Someone who wants to know what happened in a place that is still for hours
and moves for seconds: a shared fridge, a store cupboard, a basement. They
flash a board, put in a card and leave it. Later they open a page from a
computer or a phone on the same network, or on a USB cable, and go through a
day quickly. They are not expected to configure anything, and the board is
not watched while it runs.

## Recording

### REC-1: Records from power-up

**Definition**

A flashed board with a card and a camera records from power-up, with nothing
to install and nothing to configure.

**Description**

Both programs are in the image and are started at boot. Each waits for the
storage by itself, for as long as it takes. The recorder then creates its
directory, and writes the configuration with the defaults if there is none.

**Notes**

- Written in: [README](../../README.md#usage),
  [device-layout.md](../design/device-layout.md#starting-up)

### REC-2: A day is one recording

**Definition**

A day is one continuous recording: nothing between two moments of activity
is left out.

**Description**

A recorder that starts a clip when something moves loses what happens
between two clips, loses the beginning of each one, and leaves many short
files. Here the whole day is one stream, and a new day starts a new
playlist.

**Notes**

- Written in:
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#the-problem)

### REC-3: A low rate while still, the full rate while moving

**Definition**

While the scene is still it is recorded at a low rate and plays back sped
up; while something moves it is recorded at the full rate and plays in real
time.

**Description**

As shipped the low rate is 1 frame a second and the full rate 30, so a still
stretch plays 30 times faster than it happened. Both are in the
configuration, as `ivs.fps_low` and `ivs.fps_high`. A still hour costs about
a thirtieth of the storage of an hour of motion: nominally 60 MB against 1.8
GB at the shipped bitrate, which are the encoder's targets and not measured
sizes.

**Notes**

- Written in:
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#timeline-model),
  [README](../../README.md#what-it-is-for)
- The beginning of an action is lost, up to about a second: detection takes
  time and no earlier frames are kept. See
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#limitations).

### REC-4: An action is recorded whole

**Definition**

An action is recorded whole at the full rate: the rate goes back only when
nothing has moved for the merge gap.

**Description**

The merge gap is 5 seconds and can be changed. Motion begins an event and
the full rate; motion again within the gap continues both; no motion for the
gap ends both. Each event therefore ends with a few seconds of stillness at
the full rate, which shows what followed, and someone standing still for an
hour is not an event. Where an event ends and when the rate changes are one
decision.

**Notes**

- Written in: [events.md](../design/events.md#an-event),
  [issue 78](https://github.com/zhu30844/MotionSense/issues/78)
- Today the rate drops back on the first still frame, so an action is recorded
  in pieces. The merge gap takes the place of `ivs.motion_debounce_ms`.

### REC-5: The time in the picture

**Definition**

The date and time are burned into the picture, recorded and live.

**Description**

It is the local time. Its size, its margin and its corner are in the
configuration, as `osd.font_size`, `osd.margin` and `osd.position`. It is
the only time of day a recording carries for each frame.

**Notes**

- Written in: [README](../../README.md#features),
  [configuration.md](../design/configuration.md),
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#limitations)

### REC-6: Activity is stored as events

**Definition**

Each stretch of activity is stored as an event: an interval with a kind,
when it began and ended, and where it is in the recording.

**Description**

The only kind for now is motion. Times are UTC, in milliseconds. Each event
carries its own place in the recording, because still stretches are
compressed and a place on the seek bar is not a linear function of the time
of day. An event has room for a text of its own, for what a later kind needs
to say. Frame numbers and counts are not stored. Midnight ends an event, and
motion that goes on begins a new one.

**Notes**

- Written in: [events.md](../design/events.md#what-is-stored),
  [events.md](../design/events.md#interruptions)
- Today a mark is stored about once a second while there is motion, with no
  beginning, no end and no time of day.

### REC-7: A power loss costs one segment

**Definition**

A power loss costs no more than the segment being written.

**Description**

A segment is one group of pictures, 60 frames as shipped: 2 seconds while
something moves, and up to a minute of the real day while the scene is
still. The open segment is held in memory until it is cut.

**Notes**

- Written in:
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#segments-and-the-gop)

### REC-8: An open event is closed after a power loss

**Definition**

An event that was open when power was lost gets its end at the next start.

**Description**

An event is written when it begins, without an end, and the end is filled in
when it ends. After a power loss the recorder fills in the missing end with
the point recording actually reached, which the playlist gives.

**Notes**

- Written in: [events.md](../design/events.md#interruptions)

### REC-9: Recording outlasts a full card

**Definition**

Recording does not stop when the storage fills: below a set amount of free
space the oldest day is deleted.

**Description**

The amount is `storage.disk_free_min_mb`, 2 GB as shipped. Free space is
looked at every `storage.cleanup_every_ts` segments, 20 as shipped. Footage
goes by whole days.

**Notes**

- Written in: [README](../../README.md#requirements),
  [configuration.md](../design/configuration.md)

### REC-10: Nothing is written without storage

**Definition**

With no storage mounted nothing is written anywhere, and recording starts
when the storage appears.

**Description**

The board file says where the storage is and that it may be absent. A
missing card must never send recordings to flash. The recorder waits for as
long as it takes, and the watchdog is not armed while it waits.

**Notes**

- Written in: [board-file.md](../design/board-file.md),
  [device-layout.md](../design/device-layout.md#starting-up),
  [supervision.md](../design/supervision.md)

### REC-11: One file of settings

**Definition**

What the user may change about recording, detection, the timestamp and
cleanup is in one file, and a board without the file records with the
defaults.

**Description**

The file is `config.json`. The recorder writes it with the defaults when
there is none, and reads it once at start. A missing key takes its default.
A value of the wrong type is ignored, with a warning in the log. A file that
is not valid JSON is left as it is, and the defaults are used.

**Notes**

- Written in: [configuration.md](../design/configuration.md)
- Where the file is kept is to change: STO-4.

### REC-12: Light alone does not trigger

**Definition**

A change of light alone does not switch the recording to the full rate.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#features)
- The milestones call it ambient light compensation, or an alternative.

### REC-13: A person is detected

**Definition**

A person in the picture is detected, on the NPU.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#features),
  [events.md](../design/events.md#an-event)
- A person is foreseen as one more kind of event.

## The front end

The front end is the pages. It is being redone for 2.0, so every requirement
here is marked as being reworked.

### FE-1: The live page

**Definition**

A page plays the live picture in real time.

**Description**

The picture is H264 over WebRTC, played in a `<video>` element. It is on the
hand-written pages and on the Vue pages under `/v2/`.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#front-end),
  [api.md](../web/api.md#endpoints)

### FE-2: The calendar

**Definition**

A calendar shows which days have footage, and how much activity each had.

**Description**

A day's colour says how much activity it had: the number of events in the
day, or the time they cover. Which of the two is shown is the page's choice.

**Notes**

- Written in: [README](../../README.md#screenshots),
  [events.md](../design/events.md#summaries)

### FE-3: Playback of a day

**Definition**

A day plays as one recording, with every stretch of activity marked on the
seek bar.

**Description**

What a page shows is in its address, so a day can be bookmarked:
`/#/playback/2026-11-22`.

**Notes**

- Written in: [README](../../README.md#what-it-is-for),
  [api.md](../web/api.md#pages)
- Going to a time of day is not possible with the recordings as they are built
  today. See
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#limitations).

### FE-4: The status page

**Definition**

A page shows the board's state.

**Description**

The values are those of BE-2. The page formats them: the endpoint sends raw
values.

**Notes**

- Written in: [README](../../README.md#features),
  [api.md](../web/api.md#fields)

### FE-5: One application on Vue

**Definition**

The pages are one application on Vue and Vite, with every function the
hand-written pages have.

**Description**

Its routes are hash routes, since the agent serves files and has no fallback
to `index.html`. Until they replace the hand-written pages, the Vue pages
sit under `/v2/`.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#front-end),
  [api.md](../web/api.md#pages)

### FE-6: The log page

**Definition**

A page shows the log, and with it safe mode and the count of bad boots.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#front-end),
  [supervision.md](../design/supervision.md)
- There is none yet. Safe mode and the count of bad boots are those of RUN-4.

### FE-7: The update page

**Definition**

A page from which an update package is sent.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#updates),
  [updates.md](../design/updates.md)
- There is none yet. The endpoint it is to call exists: UPD-1. Today the
  result of an update is looked at over adb.

### FE-8: The settings page

**Definition**

A page on which the user changes the settings.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#boards),
  [api.md](../web/api.md#endpoints)
- There is none yet, and it is not decided: the documents speak of it as
  something to come. It is to call BE-6.

### FE-9: The pan-tilt head, from the live page

**Definition**

The pan-tilt head is operated from the live page.

**Description**

The head carries the camera, and has two servos: one pans and one tilts.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#decided),
  [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md)
- Not built. It calls BE-7.

### FE-10: Temperature and humidity on the timeline

**Definition**

The recorded temperature and humidity are shown on the playback timeline.

**Description**

None yet.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#decided),
  [milestones.md](../roadmap/milestones.md#the-baseboard)
- Not built. The readings come from BE-9.

## The back end

The back end is what the agent serves the pages. It is being redone for 2.0,
so every requirement here is marked as being reworked.

### BE-1: The live picture, for four viewers

**Definition**

The live picture is served to up to four viewers at once.

**Description**

A viewer starts with one exchange: the browser's offer goes to `POST
/api/stream`, and the answer comes back with every address the board can be
reached at. The picture then goes from the agent to the browser over UDP,
not through the HTTP server. A fifth viewer gets 503. The live picture is
always in real time, whatever rate the recording is at.

**Notes**

- Written in: [api.md](../web/api.md#endpoints),
  [adaptive-timelapse-pts.md](../design/adaptive-timelapse-pts.md#timeline-model)

### BE-2: The board's state

**Definition**

The board reports its own state: version, uptime, memory, processor use,
temperature and the last day with footage.

**Description**

It is `GET /api/status`. What the board cannot tell is `null`. The load
average is left out: it reads about 10 on a board that does nothing.

**Notes**

- Written in: [api.md](../web/api.md#fields),
  [api.md](../web/api.md#not-shown)
- An older set of formatted fields is still sent beside these, for the
  hand-written pages: see BE-5.

### BE-3: Days and what they hold

**Definition**

The board says which days have footage, and for one day its segments and
where the activity is.

**Description**

They are `GET /api/recordings/calendar` and `GET /api/recordings/{date}`.
The recordings themselves are files under `/media/`. Measured on a Pro Max
with today's databases: the calendar takes 8 ms, and a whole day with 3,400
marks about 135 ms.

**Notes**

- Written in: [api.md](../web/api.md#routes),
  [events.md](../design/events.md#summaries)

### BE-4: Three kinds of address

**Definition**

Pages, endpoints and recordings are three kinds of address that cannot
collide.

**Description**

`/api/` holds the endpoints, `/media/` the recordings, and anything else is
a page.

**Notes**

- Written in: [api.md](../web/api.md#three-namespaces)

### BE-5: The rules for fields

**Definition**

Every endpoint follows the same rules for its fields.

**Description**

Names are in camelCase. Values are raw, with the unit in the name. Dates are
`YYYY-MM-DD` and times are RFC 3339. What the board cannot tell is `null`.

**Notes**

- Written in: [api.md](../web/api.md#fields),
  [milestones.md](../roadmap/milestones.md#front-end)
- Three things still break them: the formatted fields in `/api/status`, the
  start of a recording given as a time of day, and `state` in the calendar
  given as a number.

### BE-6: Settings, through an endpoint

**Definition**

The settings are read and replaced through an endpoint.

**Description**

`GET /api/config` reads them and `PUT /api/config` replaces them.

**Notes**

- Written in: [api.md](../web/api.md#endpoints)
- There is none yet. With it the agent becomes the writer of the settings,
  which are to be kept on the board: STO-4.

### BE-7: An endpoint that moves the pan-tilt head

**Definition**

The pan-tilt head is moved through an endpoint.

**Description**

The servos are driven by PWM, and the pulses stop after each move, so that a
servo does not jitter at rest. A servo whose module has failed gets no
pulse.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#decided),
  [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md),
  [modules.md](../design/modules.md#two-kinds-of-failure)
- There is none yet. Code for the servo is in `agent/internal/peripheral`, and
  nothing uses it. FE-9 calls this endpoint.

### BE-8: An authentication middleware

**Definition**

A request passes an authentication middleware before it reaches a route.

**Description**

None yet.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#decided)
- There is none yet. Which routes it guards and how a user logs in are not
  designed. UPD-6 and ACC-1 rest on it.

### BE-9: Temperature and humidity are recorded

**Definition**

Temperature and humidity are recorded, and offered to the pages.

**Description**

The agent reads the baseboard's sensor, an SHT40, and stores the readings on
the card. A reading that could not be taken is missing from the record:
nothing is filled in.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#decided),
  [milestones.md](../roadmap/milestones.md#the-baseboard),
  [modules.md](../design/modules.md#two-kinds-of-failure)
- Not built. FE-10 shows the readings.

## Storage

### STO-1: Storage where the image says

**Definition**

Recordings, configuration and logs go to removable storage whose place the
image states, so an SD card and a USB drive are the same to the programs.

**Description**

The place is `storage.root` in the board file, `/mnt/sdcard` when the key is
missing. `DCIM/` and `MotionSense/` are created under it.

**Notes**

- Written in: [board-file.md](../design/board-file.md)

### STO-2: An ext4 card is enough

**Definition**

An ext4 card without the `orphan_file` feature is enough: the board asks for
no other preparation.

**Description**

The board's 5.10 kernel cannot mount a file system with that feature
read-write, and e2fsprogs 1.47 and later turn it on by default; the README
has the commands. A card may not answer at the first probe, so the device
tree lets the kernel try again. Measured on a 119 GiB card: 19 MB/s written
in sequence, far more than recording needs.

**Notes**

- Written in: [sd-card.md](../design/sd-card.md),
  [README](../../README.md#usage)

### STO-3: A tree of another version is set aside

**Definition**

A recording tree of another version is set aside whole: it is not converted,
and cleanup never deletes it.

**Description**

The tree has one version number. A recorder that finds another one renames
`DCIM` to `DCIM-v<number>` and starts an empty tree: one rename, which a
power loss cannot leave half done. The old footage is still ordinary HLS.
The status page says how much room old versions hold and offers to format
the card; a script on the board does the formatting, and the agent only asks
for it.

**Notes**

- Written in: [events.md](../design/events.md#versions)

### STO-4: Nothing secret on the card

**Definition**

The card holds recordings and nothing secret: settings and secrets are kept
on the board.

**Description**

The card is neither secret nor trusted: whoever holds it can read everything
on it, and what is on it may have been changed. The secrets are the
password's hash, the sessions and, later, Wi-Fi credentials. They are kept
in `/userdata`, and the settings move there too.

**Notes**

- Written in: [events.md](../design/events.md#where-things-live),
  [milestones.md](../roadmap/milestones.md#recording)
- Today `config.json` is on the card.

### STO-5: A factory reset, by a button

**Definition**

Holding a button on a running board erases the settings and secrets.

**Description**

It is done by recovery, because the running system cannot format what it has
mounted. It is also the answer to a forgotten password. The BOOT button
serves: the kernel reports it as a key while the system runs. Held while
power is applied it puts the chip in Maskrom mode instead, so the gesture is
a long press on a running board.

**Notes**

- Written in: [events.md](../design/events.md#where-things-live),
  [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md)
- In the enclosure the BOOT button is reached through a pinhole.

### STO-6: The card plays on a computer

**Definition**

The footage on the card plays on a computer without the board.

**Description**

The recordings are ordinary HLS, on a file system a computer reads, and they
are not encrypted. Encrypting them would need the key on the board, so it
would only stop someone who takes the card and leaves the board.

**Notes**

- Written in: [events.md](../design/events.md#where-things-live)

## Running unattended

### RUN-1: A program that exits is started again

**Definition**

A program that exits is started again.

**Description**

The start script runs one loop for each program and starts it again two
seconds after it exits. Stopping the service ends the loop first, so nothing
comes back during an upgrade.

**Notes**

- Written in: [supervision.md](../design/supervision.md)

### RUN-2: A stalled recorder resets the board

**Definition**

A recorder that has stopped storing frames, for whatever reason, resets the
board within about 45 seconds.

**Description**

The recorder feeds the hardware watchdog only while frames are being stored,
so a hung process, a stalled capture and a blocked card all end the same
way. A clean stop disarms it.

**Notes**

- Written in: [supervision.md](../design/supervision.md),
  [decisions.md](../roadmap/decisions.md#looked-at-and-left-as-it-is)
- The watchdog stays armed while the recorder is torn down, so a recorder that
  crashes on its way out resets the board too. It was looked at and left as it
  is: [issue 100](https://github.com/zhu30844/MotionSense/issues/100).

### RUN-3: Only recording resets the board

**Definition**

Only recording may reset the board: a hung page, a failed part and a lost
network never do.

**Description**

The agent never touches the watchdog. The board is never reset to get the
network back, also when every interface is down: recording goes on, and a
reset would lose a piece of it.

**Notes**

- Written in: [supervision.md](../design/supervision.md),
  [decisions.md](../roadmap/decisions.md#decided),
  [modules.md](../design/modules.md#two-kinds-of-failure)

### RUN-4: A board that keeps failing stays reachable

**Definition**

A board whose recorder keeps failing stops trying and stays reachable, so
that it can be looked at and updated.

**Description**

Five exits in a row, each within a minute of its start, reboot the board.
Every boot is counted, and five minutes of recording set the count back to
zero. A boot that finds the count above five starts the agent without the
recorder, which is safe mode. The next power cycle tries again.

**Notes**

- Written in: [supervision.md](../design/supervision.md)

### RUN-5: Recorder and web interface fail apart

**Definition**

The recorder and the web interface fail apart: either can stop or be
restarted without the other.

**Description**

They are two programs joined by one socket, which carries the live picture
and nothing else. Recording does not go through it.

**Notes**

- Written in: [README](../../README.md#how-it-fits-together),
  [device-layout.md](../design/device-layout.md#starting-up)

### RUN-6: A missing part does not stop the rest

**Definition**

A part the board lacks, or one that has failed, does not stop the rest, and
its state can be seen.

**Description**

The agent keeps one state for each part: absent, starting, running, failed
or given up. A failed sensor is looked for again once a minute, and given up
after five tries. Every part is compiled in, and the user cannot switch one
off.

**Notes**

- Written in: [modules.md](../design/modules.md),
  [milestones.md](../roadmap/milestones.md#the-baseboard)
- Not built. What is not settled is listed in
  [modules.md](../design/modules.md#not-settled).

### RUN-7: The safe-stop button

**Definition**

Pressing the safe-stop button on the baseboard stops the recorder cleanly.

**Description**

None yet.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#decided),
  [milestones.md](../roadmap/milestones.md#the-baseboard)
- Not designed: today the start script starts a recorder that has exited
  again, as RUN-1 has it.

## Time

### TIME-1: Local time

**Definition**

Times are shown and recorded in the local zone, daylight saving included,
from a zone the image carries.

**Description**

The image has no zone database. It carries one zone as a POSIX string, which
both programs read.

**Notes**

- Written in: [timezone.md](../design/timezone.md)
- Tried with two zones that have a rule for daylight saving. No board has been
  run in such a zone. A zone whose name is in angle brackets is not read by
  the agent.

### TIME-2: The time is set from a computer

**Definition**

The time can be set from a computer.

**Description**

`./ms time` sets the system's time and writes it to the clock.

**Notes**

- Written in: [timezone.md](../design/timezone.md),
  [clocks.md](../design/clocks.md)
- It needs adb. Nothing corrects the time afterwards: the image has no ntpd.

### TIME-3: The time is kept without a network

**Definition**

A board keeps the time without a network: the better clock is believed, and
a board with no clock to believe starts no earlier than a date the image
carries.

**Description**

At boot the first of these that holds sets the time: the baseboard's DS3231,
when it answers and its time is valid; the SoC's own clock, when what it
holds is not before the floor; the floor, a date the image carries. A script
chooses, not the kernel, since one image runs with and without a baseboard.
A time set from outside is written to both clocks.

**Notes**

- Written in: [clocks.md](../design/clocks.md),
  [issue 109](https://github.com/zhu30844/MotionSense/issues/109),
  [milestones.md](../roadmap/milestones.md#the-baseboard)
- Not built. The SoC's clock was measured to drift about two minutes a week.

### TIME-4: The time is set without a computer

**Definition**

The time can be set by someone with no computer and no network.

**Description**

None yet.

**Notes**

- Written in: [clocks.md](../design/clocks.md#setting-it-the-first-time)
- Wanted and not designed. The simplest way thought of is the browser's time,
  sent when a page is opened.

## Network

### NET-1: An address by DHCP on Ethernet

**Definition**

On Ethernet the board takes its address from the network's DHCP server.

**Description**

None yet.

**Notes**

- Written in: [README](../../README.md#usage),
  [modules.md](../design/modules.md#the-fallback-address-on-ethernet)
- The board hands out no addresses on Ethernet.

### NET-2: A network card on a USB cable

**Definition**

On a USB cable to a computer or a phone the board is a network card with a
fixed address, and hands the other end its address.

**Description**

The board is at `172.32.0.93`. The other end gets one of ten addresses, with
no router and no DNS server in the lease, so its own way to the internet is
left alone. The card is NCM, which Linux, macOS, Windows 11 and Android take
up. After the cable is pulled and put back, the board is on the bus again in
about two seconds.

**Notes**

- Written in: [usb-network.md](../design/usb-network.md),
  [decisions.md](../roadmap/decisions.md#decided)
- Tried with Linux, and with Android by hand. Not tried with macOS and
  Windows.

### NET-3: Hardware addresses that stay

**Definition**

The board's hardware addresses, on Ethernet and on USB, are the same at
every boot and after the image is flashed again.

**Description**

Each is worked out from the chip's serial. The Ethernet address is kept in
vendor storage, which neither an update nor a reflash writes. An address a
factory wrote there, and one marked as chosen by hand, are left alone.

**Notes**

- Written in: [ethernet-address.md](../design/ethernet-address.md),
  [usb-network.md](../design/usb-network.md)
- Taking the address from the chip on the baseboard is part of PLAT-4.

### NET-4: A fixed address when nobody answers

**Definition**

When no DHCP server answers on Ethernet the board takes a fixed address, so
a computer wired straight to it and set by hand reaches it.

**Description**

The address is `10.93.0.1`, with netmask `255.255.255.0`. The board still
hands out no addresses on Ethernet. Every board has the same address, so two
of them on one switch with no DHCP server collide; the address is to be in
the manual and on the label.

**Notes**

- Written in:
  [modules.md](../design/modules.md#the-fallback-address-on-ethernet),
  [decisions.md](../roadmap/decisions.md#decided)
- Not built and not tried.

### NET-5: Wi-Fi

**Definition**

The board is reached over Wi-Fi, as a client or as an access point.

**Description**

The provisional plan: pressing the network button opens an access point for
ten minutes, through which only the camera can be reached. Its password is a
default for each device, printed on the label, and the OLED shows a QR code
that joins it.

**Notes**

- Written in:
  [milestones.md](../roadmap/milestones.md#the-network-button-a-provisional-plan),
  [decisions.md](../roadmap/decisions.md#decided)
- None of it is built and it may change. It waits for the Wi-Fi card. The
  network button stays after 2.0 for now.

### NET-6: A host name with the serial

**Definition**

The board's host name ends in four characters of the chip's serial, so that
the label on the case can match it.

**Description**

None yet.

**Notes**

- Written in: [decisions.md](../roadmap/decisions.md#open)
- Not built.

## Updates

### UPD-1: Updated with one package

**Definition**

A running board is updated by sending it one package over HTTP.

**Description**

The package is a plain tar: a manifest, checksums and up to four images. It
goes to `PUT /api/update` as the body. The board answers, reboots, and its
recovery system writes the images.

**Notes**

- Written in: [updates.md](../design/updates.md),
  [api.md](../web/api.md#endpoints)

### UPD-2: An update outlasts a power loss

**Definition**

A power loss at any point of an update leaves a board that boots and
finishes the update.

**Description**

The mark that sends the board into recovery is cleared last, so a flash that
lost power starts over. The boot loader is never written. Recovery itself is
rewritten from the running system, before any mark is set.

**Notes**

- Written in: [updates.md](../design/updates.md)
- Tried by pulling power while the root file system was being written. Not
  covered: a new system that is flashed completely and still does not boot
  needs a reflash over USB.

### UPD-3: A wrong package is refused

**Definition**

A package for another board, one that is damaged and one that carries a part
that must not be written are refused before anything is erased.

**Description**

A package is checked twice: by the running system before the reboot, and by
recovery before it erases. One that is turned down is removed, and the
reason goes back to whoever sent it.

**Notes**

- Written in: [updates.md](../design/updates.md)
- Packages are not signed.

### UPD-4: The version can be seen

**Definition**

The board says which version it runs, so that it can be seen whether an
update took.

**Description**

It is in `/api/status` and on the status page.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#updates),
  [updates.md](../design/updates.md)

### UPD-5: A partition table made for updating

**Definition**

The partition table that updating needs is in place before 2.0 ships, so
that no later version asks for a reflash on its account.

**Description**

It has `misc`, `recovery` and a `userdata` large enough for the largest
possible package.

**Notes**

- Written in: [partitions.md](../design/partitions.md),
  [milestones.md](../roadmap/milestones.md#updates)

### UPD-6: No update without a login

**Definition**

Nobody updates the board without logging in.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#updates),
  [updates.md](../design/updates.md)
- Today anyone who can reach the agent can flash the board. It rests on BE-8.

## Who may get in

### ACC-1: A login

**Definition**

A login keeps out people on the network.

**Description**

It is not meant to keep out people who can touch the board: they can pull
the card or flash it again. The password's hash and the sessions are kept on
the board. A forgotten password is answered by STO-5.

**Notes**

- Written in: [events.md](../design/events.md#where-things-live),
  [milestones.md](../roadmap/milestones.md#features),
  [README](../../README.md#scope)
- Until then anyone who can reach the board can watch, and can flash it; the
  README says to use it only on a network one controls. It rests on BE-8.

## What it runs on

### PLAT-1: The Pro Max

**Definition**

The image runs on the Luckfox Pico Pro Max: RV1106, 256 MB of SPI NAND.

**Description**

None yet.

**Notes**

- Written in: [README](../../README.md#requirements),
  [partitions.md](../design/partitions.md)

### PLAT-2: One image, with and without a baseboard

**Definition**

One image runs on a core board with a baseboard and on one without.

**Description**

None yet.

**Notes**

- Written in: [clocks.md](../design/clocks.md#it-is-chosen-in-user-space),
  [modules.md](../design/modules.md#not-settled)
- How the image knows whether the baseboard's parts are to be expected is not
  settled.

### PLAT-3: The board file

**Definition**

What a board has is stated by a file in the image; the programs are the same
on every board.

**Description**

The file is `/etc/motionsense/board.json`, and it is read-only. It is apart
from the user's configuration: one says what is there, the other what the
user wants.

**Notes**

- Written in: [board-file.md](../design/board-file.md),
  [milestones.md](../roadmap/milestones.md#boards)

### PLAT-4: Everything on the baseboard is used

**Definition**

Everything on the baseboard is used.

**Description**

That is the two servos of the pan-tilt head, the OLED, the temperature and
humidity sensor, the clock, the chip with the hardware address, the second
card slot, the safe-stop button, the lights and the input voltage.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#the-baseboard),
  [DESIGN-r0.1.md](../../hardware/promax-baseboard/DESIGN-r0.1.md),
  [decisions.md](../roadmap/decisions.md#decided)
- The agent drives none of it yet. Some parts have requirements of their own:
  the servos FE-9 and BE-7, the sensor FE-10 and BE-9, the clock TIME-3, the
  safe-stop button RUN-7. The network button is NET-5.

### PLAT-5: The Pico Ultra

**Definition**

The Luckfox Pico Ultra is supported, as a product of its own, with audio.

**Description**

None yet.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#luckfox-pico-ultra),
  [decisions.md](../roadmap/decisions.md#decided)
- It gets no baseboard.

### PLAT-7: A screen, a microphone and a speaker

**Definition**

A 4-inch screen, a microphone and a speaker are supported.

**Description**

The screen is a process of its own, woken by motion. The speaker is for
prompt and greeting sounds, and for an alarm.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#features)
- None of the three is on the baseboard.

## Working on it

### DEV-1: The pages, without a board

**Definition**

The pages can be worked on without a board.

**Description**

The real recorder and the real agent run on a computer and produce data in
the board's format. The simulator imitates the flow, not the board.

**Notes**

- Written in: [milestones.md](../roadmap/milestones.md#development)

### DEV-2: The image builds on Linux

**Definition**

The image builds on an x86-64 Linux computer, in the container the SDK fork
carries.

**Description**

None yet.

**Notes**

- Written in: [README](../../README.md#building),
  [build-and-flash.md](../manual/build-and-flash.md)

## Not required

Left out on purpose. Each was decided, and a new reason is needed to open it
again.

| What | Written in |
|---|---|
| A security product. Nothing here has had a security review | [README](../../README.md#scope) |
| RTSP, and anything that needs it | [decisions.md](../roadmap/decisions.md#decided) |
| Finding the board by name on the USB network, and old versions of Windows there | [decisions.md](../roadmap/decisions.md#decided) |
| Switching a module off by the user | [decisions.md](../roadmap/decisions.md#decided) |
| Keeping recordings or configuration from 1.x: 2.0 starts from a reflash and an empty card | [milestones.md](../roadmap/milestones.md#20-milestone) |
| Going back to the version before an update | [updates.md](../design/updates.md) |
| A list of events, and thumbnails | [events.md](../design/events.md#not-in-this-design) |
| An encrypted card | [events.md](../design/events.md#where-things-live) |
| Resetting the board to get the network back | [decisions.md](../roadmap/decisions.md#decided) |
| Audio on the Pro Max | [decisions.md](../roadmap/decisions.md#decided) |
