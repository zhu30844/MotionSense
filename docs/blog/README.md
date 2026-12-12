# MotionSense blog

English | [简体中文](README_cn.md)

[docs](../README.md)

Last edited: 2026-12-13

Each post takes one thing that was worked out on the board and writes it for
someone who has the SDK and the same job to do: the method, what the SDK
expects and where in its source, the traps, the checks, and what was not
verified.

The posts are also a site with search, at
<https://zhu30844.github.io/MotionSense/>.
[The manual](../manual/blog-site.md) says how it is built.

## Index

| Written | Post | About |
|---|---|---|
| 2026-11-26 | [Putting your own app in the Rockchip SDK's build](sdk-app-build.md) | Replacing the vendor's camera program with an application of your own |
| 2026-11-26 | [Changing the partition table of a Rockchip SDK image](partitions.md) | Where the table lives, and what else has to move with it |
| 2026-11-26 | [Updating a NAND board through the SDK's recovery](recovery-updates.md) | An update over the network that survives a power cut |
| 2026-11-26 | [Giving a board network addresses that stay](network-identity.md) | Ethernet and USB addresses that do not change at every boot |
| 2026-12-04 | [CPU frequency scaling on a board with a fixed core supply](cpu-frequency.md) | Why cpufreq never starts, the fix, and what the rates really are |
| 2026-12-04 | [A wifi hotspot that sends no beacons](wifi-hotspot-beacons.md) | A hotspot on an RTL8723BS that clients cannot keep, and the line of configuration that fixes it |
