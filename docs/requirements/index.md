# Index of requirements

English | [简体中文](index_cn.md)

[docs](../README.md) / [requirements](README.md)

Last edited: 2026-12-20

Every requirement: its number, its title and where it stands. The title
leads to the document that has its definition, its description and its
notes. The list was collected on 2026-12-20 from what the other documents
already said, and the owner has added to it since; nothing was tried on a
board for it. Who it is for and what is not required are in
[scope.md](scope.md).

## How to read it

A number is never used again, also after its requirement is dropped. A new
requirement takes the next number of its group.

| State | Meaning |
|---|---|
| built | The documents say it is built on `main` |
| for 2.0 | An open item of the [2.0 milestone](../roadmap/milestones.md#20-milestone) |
| after 2.0 | Listed [after 2.0](../roadmap/milestones.md#after-20) |
| agreed | Decided and not built, with no milestone |
| open | Wanted, and not decided |
| being reworked | Part of the web interface, which is being redone for 2.0. What `main` has may be the old form, the new one or both, and none of it is promised to work until 2.0 is released |

The state follows [milestones.md](../roadmap/milestones.md): when an item is
ticked there, its row here changes in the same pull request.

## Recording

| No. | Requirement | State |
|---|---|---|
| REC-1 | [Records from power-up](recording.md#rec-1-records-from-power-up) | built |
| REC-2 | [A day is one recording](recording.md#rec-2-a-day-is-one-recording) | built |
| REC-3 | [A low rate while still, the full rate while moving](recording.md#rec-3-a-low-rate-while-still-the-full-rate-while-moving) | built |
| REC-4 | [An action is recorded whole](recording.md#rec-4-an-action-is-recorded-whole) | for 2.0 |
| REC-5 | [The time in the picture](recording.md#rec-5-the-time-in-the-picture) | built |
| REC-6 | [Activity is stored as events](recording.md#rec-6-activity-is-stored-as-events) | for 2.0 |
| REC-7 | [A power loss costs one segment](recording.md#rec-7-a-power-loss-costs-one-segment) | built |
| REC-8 | [An open event is closed after a power loss](recording.md#rec-8-an-open-event-is-closed-after-a-power-loss) | for 2.0 |
| REC-9 | [Recording outlasts a full card](recording.md#rec-9-recording-outlasts-a-full-card) | built |
| REC-10 | [Nothing is written without storage](recording.md#rec-10-nothing-is-written-without-storage) | built |
| REC-11 | [One file of settings](recording.md#rec-11-one-file-of-settings) | built |
| REC-12 | [Light alone does not trigger](recording.md#rec-12-light-alone-does-not-trigger) | after 2.0 |
| REC-13 | [A person is detected](recording.md#rec-13-a-person-is-detected) | after 2.0 |

## The web interface

What a browser gets from the board, in two groups: the front end is the
pages, and the back end is what the agent serves them. The rules a route or
a field follows are in [api.md](../web/api.md).

### The front end

| No. | Requirement | State |
|---|---|---|
| FE-1 | [The live page](front-end.md#fe-1-the-live-page) | being reworked |
| FE-2 | [The calendar](front-end.md#fe-2-the-calendar) | being reworked |
| FE-3 | [Playback of a day](front-end.md#fe-3-playback-of-a-day) | being reworked |
| FE-4 | [The status page](front-end.md#fe-4-the-status-page) | being reworked |
| FE-5 | [One application on Vue](front-end.md#fe-5-one-application-on-vue) | being reworked |
| FE-6 | [The log page](front-end.md#fe-6-the-log-page) | being reworked |
| FE-7 | [The update page](front-end.md#fe-7-the-update-page) | being reworked |
| FE-8 | [The settings page](front-end.md#fe-8-the-settings-page) | being reworked |
| FE-9 | [The pan-tilt head, from the live page](front-end.md#fe-9-the-pan-tilt-head-from-the-live-page) | being reworked |
| FE-10 | [Temperature and humidity on the timeline](front-end.md#fe-10-temperature-and-humidity-on-the-timeline) | being reworked |

### The back end

| No. | Requirement | State |
|---|---|---|
| BE-1 | [The live picture, for four viewers](back-end.md#be-1-the-live-picture-for-four-viewers) | being reworked |
| BE-2 | [The board's state](back-end.md#be-2-the-boards-state) | being reworked |
| BE-3 | [Days and what they hold](back-end.md#be-3-days-and-what-they-hold) | being reworked |
| BE-4 | [Three kinds of address](back-end.md#be-4-three-kinds-of-address) | being reworked |
| BE-5 | [The rules for fields](back-end.md#be-5-the-rules-for-fields) | being reworked |
| BE-6 | [Settings, through an endpoint](back-end.md#be-6-settings-through-an-endpoint) | being reworked |
| BE-7 | [An endpoint that moves the pan-tilt head](back-end.md#be-7-an-endpoint-that-moves-the-pan-tilt-head) | being reworked |
| BE-8 | [An authentication middleware](back-end.md#be-8-an-authentication-middleware) | being reworked |
| BE-9 | [Temperature and humidity are recorded](back-end.md#be-9-temperature-and-humidity-are-recorded) | being reworked |

## Storage

| No. | Requirement | State |
|---|---|---|
| STO-1 | [Storage where the image says](storage.md#sto-1-storage-where-the-image-says) | built |
| STO-2 | [An ext4 card is enough](storage.md#sto-2-an-ext4-card-is-enough) | built |
| STO-3 | [A tree of another version is set aside](storage.md#sto-3-a-tree-of-another-version-is-set-aside) | for 2.0 |
| STO-4 | [Nothing secret on the card](storage.md#sto-4-nothing-secret-on-the-card) | for 2.0 |
| STO-5 | [A factory reset, by a button](storage.md#sto-5-a-factory-reset-by-a-button) | for 2.0 |
| STO-6 | [The card plays on a computer](storage.md#sto-6-the-card-plays-on-a-computer) | built |

## Running unattended

| No. | Requirement | State |
|---|---|---|
| RUN-1 | [A program that exits is started again](unattended.md#run-1-a-program-that-exits-is-started-again) | built |
| RUN-2 | [A stalled recorder resets the board](unattended.md#run-2-a-stalled-recorder-resets-the-board) | built |
| RUN-3 | [Only recording resets the board](unattended.md#run-3-only-recording-resets-the-board) | built |
| RUN-4 | [A board that keeps failing stays reachable](unattended.md#run-4-a-board-that-keeps-failing-stays-reachable) | built |
| RUN-5 | [Recorder and web interface fail apart](unattended.md#run-5-recorder-and-web-interface-fail-apart) | built |
| RUN-6 | [A missing part does not stop the rest](unattended.md#run-6-a-missing-part-does-not-stop-the-rest) | for 2.0 |
| RUN-7 | [The safe-stop button](unattended.md#run-7-the-safe-stop-button) | for 2.0 |

## Time

| No. | Requirement | State |
|---|---|---|
| TIME-1 | [Local time](time.md#time-1-local-time) | built |
| TIME-2 | [The time is set from a computer](time.md#time-2-the-time-is-set-from-a-computer) | built |
| TIME-3 | [The time is kept without a network](time.md#time-3-the-time-is-kept-without-a-network) | for 2.0 |
| TIME-4 | [The time is set without a computer](time.md#time-4-the-time-is-set-without-a-computer) | open |

## Network

| No. | Requirement | State |
|---|---|---|
| NET-1 | [An address by DHCP on Ethernet](network.md#net-1-an-address-by-dhcp-on-ethernet) | built |
| NET-2 | [A network card on a USB cable](network.md#net-2-a-network-card-on-a-usb-cable) | built |
| NET-3 | [Hardware addresses that stay](network.md#net-3-hardware-addresses-that-stay) | built |
| NET-4 | [A fixed address when nobody answers](network.md#net-4-a-fixed-address-when-nobody-answers) | agreed |
| NET-5 | [Wi-Fi](network.md#net-5-wi-fi) | after 2.0 |
| NET-6 | [A host name with the serial](network.md#net-6-a-host-name-with-the-serial) | open |

## Updates

| No. | Requirement | State |
|---|---|---|
| UPD-1 | [Updated with one package](updates.md#upd-1-updated-with-one-package) | built |
| UPD-2 | [An update outlasts a power loss](updates.md#upd-2-an-update-outlasts-a-power-loss) | built |
| UPD-3 | [A wrong package is refused](updates.md#upd-3-a-wrong-package-is-refused) | built |
| UPD-4 | [The version can be seen](updates.md#upd-4-the-version-can-be-seen) | built |
| UPD-5 | [A partition table made for updating](updates.md#upd-5-a-partition-table-made-for-updating) | built |
| UPD-6 | [No update without a login](updates.md#upd-6-no-update-without-a-login) | for 2.0 |

## Who may get in

| No. | Requirement | State |
|---|---|---|
| ACC-1 | [A login](access.md#acc-1-a-login) | after 2.0 |

## What it runs on

| No. | Requirement | State |
|---|---|---|
| PLAT-1 | [The Pro Max](platform.md#plat-1-the-pro-max) | built |
| PLAT-2 | [One image, with and without a baseboard](platform.md#plat-2-one-image-with-and-without-a-baseboard) | built |
| PLAT-3 | [The board file](platform.md#plat-3-the-board-file) | built |
| PLAT-4 | [Everything on the baseboard is used](platform.md#plat-4-everything-on-the-baseboard-is-used) | for 2.0 |
| PLAT-5 | [The Pico Ultra](platform.md#plat-5-the-pico-ultra) | after 2.0 |
| PLAT-7 | [A screen, a microphone and a speaker](platform.md#plat-7-a-screen-a-microphone-and-a-speaker) | after 2.0 |

## Working on it

| No. | Requirement | State |
|---|---|---|
| DEV-1 | [The pages, without a board](development.md#dev-1-the-pages-without-a-board) | built |
| DEV-2 | [The image builds on Linux](development.md#dev-2-the-image-builds-on-linux) | built |
