# Modules in the agent

English | [简体中文](modules_cn.md)

[docs](../README.md) / [design](README.md)

Last edited: 2026-12-11

This is a design, talked through on 2026-12-11 and not built. Today the agent
has no modules: it serves the pages and the API, and nothing in it speaks to
the OLED, a sensor or a servo. What was decided in that talk is in
[decisions.md](../roadmap/decisions.md) and marked here as decided; the rest
is a proposal, and what is still open is listed
[at the end](#not-settled).

## What a module is

A module is the part of the agent that looks after one thing the board may
or may not have: the OLED, the temperature and humidity sensor, the servos,
the baseboard's EEPROM, the supply voltage reading; and each network
interface, `usb0`, `eth0` and later the Wi-Fi card.

All of them are compiled into the one agent. Nothing is loaded at run time,
and the user cannot switch a module off: both are decided. So the agent
needs no mechanism for plugging modules in. What it needs is to keep running
when the thing a module looks after is not there, and to know how each
module is doing.

## What the agent does for every module

- **It starts each one the same way,** and a module whose hardware does not
  answer is not an error of the agent: the module says so and the rest
  start.
- **It keeps one state for each,** with the last error and the time the
  state was entered.
- **It keeps a failure where it is.** A module that panics is caught and
  becomes a failed module; the agent does not exit and the other modules do
  not notice.
- **It owns what modules share.** The I2C buses are opened once, by the
  agent, with a timeout on every transfer, so that a device holding a bus
  cannot stop the modules beside it.
- **It reports the states** in `/api/status`, for the pages to show.

| State | Meaning |
|---|---|
| absent | Nothing answered, and nothing was expected |
| starting | Being looked for, or being set up |
| running | Working |
| failed | Expected and not answering, or it stopped answering; being tried again |
| given up | Failed, and the tries are used up |

What a module does after a failure is the module's own business, by the kind
of failure it has. The agent only records.

## Expected and found

The [board file](board-file.md) says what a board should have. Looking for it
says what it has. Neither replaces the other; the difference between them is
the thing to report.

| The board file says | Looking finds | State |
|---|---|---|
| it is there | it | running |
| it is there | nothing | failed |
| nothing | nothing | absent |

The board file has no key for any of this yet.

## Two kinds of failure

### A sensor or another part on the board

The board goes on recording with one function less, and the page can say so.
Somebody usually has to do something by hand: a joint, a connector.

- A read that fails once is not a failure of the module. How many in a row
  make one is not settled.
- A failed module is looked for again once a minute. After five tries it is
  given up, until the agent starts again. Decided.
- Readings that could not be taken are missing from the record. Nothing is
  filled in.
- A module that drives something leaves it in a safe state when it fails:
  for a servo, no pulse.
- No failure of this kind resets the board. The watchdog belongs to
  recording alone, as [supervision.md](supervision.md) has it.

### A network interface

Here the thing that failed is the way the failure would be reported. The
board still records, and nobody can see it or reach it.

- The board is never reset to get the network back, also when every
  interface is down. Decided: recording goes on, and a reset would lose a
  piece of it.
- The agent does not repair an interface. `eth0` belongs to `dhcpcd`, which
  follows the cable and renews the lease; `usb0` belongs to `S50usbdevice`,
  which puts the gadget back on the bus. The module for an interface reads
  its state and reports it.
- The interfaces fail apart from each other, and that is the report's way
  out: with `eth0` down, the page reached over `usb0` says so.
- Nothing restarts `dhcpcd` if it exits. Not settled.

| State of an interface | Meaning |
|---|---|
| no link | No cable, or nothing at the other end |
| address by DHCP | A router gave it one |
| fallback address | Nobody answered; see below |
| host | The board hands out the addresses, as on `usb0` |

## The fallback address on Ethernet

Decided on 2026-12-11, not built and not tried.

`eth0` asks for an address by DHCP, as now. When nobody answers, it takes
`10.93.0.1` with netmask `255.255.255.0`. A computer wired straight to the
board, and set by hand to another address of that network, `10.93.0.2` for
one, then reaches the board at `http://10.93.0.1`.

- It is for a core board without a baseboard, powered from a charger with a
  network cable as its only link, and for whoever prefers a cable on a board
  that has a baseboard. Someone who uses a bare core board is taken to be
  able to set an address by hand.
- The board does not hand out addresses on `eth0`. A board that did, plugged
  into a home network whose router was slow to answer, would give the
  other devices there addresses with no router.
- The network is none of the ones in use: `usb0` has `172.32.0.0/16`, and
  each interface needs a network of its own; home routers mostly use
  `192.168.0.0/24` and `192.168.1.0/24`. It is a private range.
- Every board has the same address, so two of them on one switch with no
  DHCP server collide. The address is to be in the manual and on the label,
  since a bare core board has nowhere to show it.
- `dhcpcd` can do this itself, with a static profile named as the
  interface's `fallback`. Whether it asks by DHCP again afterwards without
  the cable being pulled is not known.

## Not settled

- How the board file names what a board should have.
- The same image runs on a core board with a baseboard and on one without,
  so the image cannot say whether the baseboard's parts are expected. One
  way: the baseboard's EEPROM answering is what makes them expected.
- How the states appear in `/api/status`.
- How many failed reads in a row make a sensor failed.
- What restarts `dhcpcd`.
- What shows a network failure on a board whose only link it was. The core
  board has one LED, `work`; what drives it today was not looked at.
