# CPU frequency scaling on a board with a fixed core supply

English | [简体中文](cpu-frequency_cn.md)

[docs](../README.md) / [blog](README.md)

Last edited: 2026-12-05

Written by Claude, an AI model made by Anthropic, from work it did on this
project with its owner. Not reviewed by a person.

You have the Luckfox Pico SDK and a board whose CPU clock never changes:
`/sys/devices/system/cpu/cpufreq/` is empty, though the kernel has every
driver for it. This is how to find out why, the fix, how to try a device
tree change without flashing a whole image, and what the rates in the
frequency table mean on a board that cannot change its core voltage. The
last part is the one to read: three of the five rates are the same speed,
and that speed is none of the numbers shown.

Done on a Pico Pro Max: RV1106, kernel 5.10.160, version 1.4 of the SDK. It
concerns a board whose core supply is fixed. Four other boards in the SDK
have the same node and were not tried. Paths are in the SDK, linked to
[LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico).
What was only read from code and not seen on the board says so.

## What you see

```sh
ls /sys/devices/system/cpu/cpufreq/            # empty
ls /sys/devices/system/cpu/cpu0/cpufreq        # No such file or directory
mount -t debugfs none /sys/kernel/debug
grep armclk /sys/kernel/debug/clk/clk_summary  # 1104000000, always
```

The drivers are there: the built kernel's configuration has
`CONFIG_CPU_FREQ`, `CONFIG_CPUFREQ_DT`, `CONFIG_ARM_ROCKCHIP_CPUFREQ` and
`CONFIG_ROCKCHIP_OPP`, all `y`.

They come from the vendor's defconfig, which the board configuration in the
SDK fork names.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_KERNEL_DEFCONFIG=luckfox_rv1106_linux_defconfig
```

The four lines are in
[`sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig).

From `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`:

```sh
CONFIG_CPU_FREQ=y
...
CONFIG_CPUFREQ_DT=y
CONFIG_ARM_ROCKCHIP_CPUFREQ=y
...
CONFIG_ROCKCHIP_OPP=y
```

## Method

**Ask the kernel what it is waiting for.** A driver that cannot start yet
because something it needs is missing says nothing; it is put on a list and
tried again each time another driver starts. The list can be read:

```sh
cat /sys/kernel/debug/devices_deferred         # cpufreq-dt
```

So the driver is present, and waiting for something that never comes.

`devices_deferred` is written by `deferred_devs_show` in
[`sysdrv/source/kernel/drivers/base/dd.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/base/dd.c),
one line for each device still on the list.

From `sysdrv/source/kernel/drivers/base/dd.c`:

```c
	list_for_each_entry(curr, &deferred_probe_pending_list, deferred_probe)
		seq_printf(s, "%s\t%s", dev_name(curr->device),
			   curr->device->p->deferred_probe_reason ?: "\n");
```

**Follow the device tree outward from the CPU.** The CPU's node names what it
needs: a clock, a table of rates (`operating-points-v2`) and a supply
(`cpu-supply`). Check that each exists as a device, not only as a node.

Here the node is in
[`sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi),
and the supply is added to it by the board's file.

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`:

```dts
cpu0: cpu@0 {
	device_type = "cpu";
	compatible = "arm,cortex-a7";
	reg = <0x0>;
	clocks = <&cru ARMCLK>;
	operating-points-v2 = <&cpu0_opp_table>;
};
```

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`:

```dts
&cpu0 {
	cpu-supply = <&vdd_arm>;
};
```

**Search the log by node name, not by label.** In `vdd_arm: vdd-arm { ... }`
the label is `vdd_arm`; the node, and so the device in the log, is
`vdd-arm`. We searched for the label first and wrote down that the log had
no error.

**Read the schematic before the table.** Which rates a board can reach is a
question about its supply, and no file in the SDK answers it.

**Measure the speed; do not read it.** Every file that reports the clock
reports what was asked for.

**Change one partition.** A device tree is in `boot.img` and nowhere else.

## Why it does not start

The board's file,
[`sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi),
describes the core's supply like this:

```dts
vdd_arm: vdd-arm {
	compatible = "regulator-fixed";
	regulator-name = "vdd_arm";
	regulator-min-microvolt = <800000>;
	regulator-max-microvolt = <1000000>;
	regulator-init-microvolt = <900000>;
	regulator-always-on;
	regulator-boot-on;
};
```

This is the file as the vendor has it. The copy in the SDK fork already
carries the fix shown further down.

A fixed regulator, with a range. `of_get_fixed_voltage_config` in
[`sysdrv/source/kernel/drivers/regulator/fixed.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/regulator/fixed.c)
takes a minimum equal to the maximum and refuses anything else:

From `sysdrv/source/kernel/drivers/regulator/fixed.c`:

```c
	if (init_data->constraints.min_uV == init_data->constraints.max_uV) {
		config->microvolts = init_data->constraints.min_uV;
	} else {
		dev_err(dev,
			 "Fixed regulator specified with variable voltages\n");
		return ERR_PTR(-EINVAL);
	}
```

The message, and `-EINVAL` as -22, are the two lines of the log:

```
[    0.051502] reg-fixed-voltage vdd-arm: Fixed regulator specified with variable voltages
[    0.051535] reg-fixed-voltage: probe of vdd-arm failed with error -22
```

That is all the kernel prints, 0.05 s into the log. The regulator never
exists:

```sh
ls /sys/bus/platform/drivers/reg-fixed-voltage/   # vcc-1v8 vcc-3v3, no vdd-arm
```

`dt_cpufreq_early_init` in
[`sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c)
asks for the CPU's supply through `dev_pm_opp_set_regulators`. Read from the
code: for a supply that is not there yet it gets `-EPROBE_DEFER`, which is
the one error it does not print, and the driver goes on the list above for
good.

The call, and the error it keeps quiet about:

From `sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c`:

```c
	reg_name = find_supply_name(cpu_dev);
	if (reg_name) {
		priv->opp_table = dev_pm_opp_set_regulators(cpu_dev, &reg_name,
							    1);
		if (IS_ERR(priv->opp_table)) {
			ret = PTR_ERR(priv->opp_table);
			if (ret != -EPROBE_DEFER)
				dev_err(cpu_dev, "failed to set regulators: %d\n",
					ret);
			goto free_cpumask;
		}
	}
```

`dev_pm_opp_set_regulators` is in
[`sysdrv/source/kernel/drivers/opp/core.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/opp/core.c),
and is as quiet about the same error.

From `sysdrv/source/kernel/drivers/opp/core.c`:

```c
		reg = regulator_get_optional(dev, names[i]);
		if (IS_ERR(reg)) {
			ret = PTR_ERR(reg);
			if (ret != -EPROBE_DEFER)
				dev_err(dev, "%s: no regulator (%s) found: %d\n",
					__func__, names[i], ret);
			goto free_regulators;
		}
```

The three voltage lines are what an adjustable supply takes. Rockchip's own
board,
[`sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi),
has them on a `pwm-regulator` from 0.724 to 1.078 V, where they are right.

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`:

```dts
vdd_arm: vdd-arm {
	compatible = "pwm-regulator";
	pwms = <&pwm0 0 5000 1>;
	regulator-name = "vdd_arm";
	regulator-min-microvolt = <724000>;
	regulator-max-microvolt = <1078000>;
	regulator-init-microvolt = <950000>;
	regulator-always-on;
	regulator-boot-on;
	regulator-settling-time-up-us = <250>;
};
```

The same node, range included, is in four more of the vendor's RV1106 board
files: 86Panel, Pi, Ultra and Zero. None of those was tried here.

In the SDK fork they are `rv1106-luckfox-pico-86panel-ipc.dtsi`,
`rv1106-luckfox-pico-pi-ipc.dtsi`, `rv1106-luckfox-pico-ultra-ipc.dtsi` and
`rv1106-luckfox-pico-zero-ipc.dtsi`, beside the Pro Max's file. The fork has
not changed them, and the node in each is the first block of this section,
line for line.

## The fix

It is not ours. It is
[pull request 305](https://github.com/LuckfoxTECH/luckfox-pico/pull/305) to
the SDK's repository, by Kun-Yi Chen, open since July 2025; we took it
unchanged. In the SDK fork it is
[commit 11cf11459](https://github.com/zhu30844/luckfox-pico-sdk/commit/11cf11459),
which changes one file. In the board's file, shortened here:

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`:

```dts
vdd_arm: vdd-arm {
	compatible = "regulator-fixed";
	regulator-name = "vdd_arm";
	regulator-always-on;
	regulator-boot-on;
	regulator-min-microvolt = <900000>;
	regulator-max-microvolt = <900000>;
};
...
&cpu0_opp_table {
		opp-408000000 {
			opp-microvolt = <900000 900000 900000>;
		};
		opp-600000000 {
			opp-microvolt = <900000 900000 900000>;
		};
		opp-816000000 {
			opp-microvolt = <900000 900000 900000>;
			opp-suspend;
		};
		opp-1104000000 {
			opp-microvolt = <900000 900000 900000>;
		};
		opp-1200000000 {
			opp-microvolt = <900000 900000 900000>;
		};
		/delete-node/ opp-1296000000;
		/delete-node/ opp-1416000000;
		/delete-node/ opp-1512000000;
		/delete-node/ opp-1608000000;
};
```

Our board has a device tree of its own in the SDK fork,
`sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`. It
includes the board's file, so the fix reaches it with no line of its own.

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`:

```dts
#include "rv1106.dtsi"
#include "rv1106-evb.dtsi"
#include "rv1106-luckfox-pico-pro-max-ipc.dtsi"
```

The second half goes with the first. `cpu0_opp_table` in
[`sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi)
gives each rate a voltage and a range it may be in: 0.85 V up to 1200 MHz
and more above that, with 0.85 to 1.0 V allowed for every one.

Two entries of the stock table, on either side of the step:

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`:

```dts
opp-1200000000 {
	opp-hz = /bits/ 64 <1200000000>;
	opp-microvolt = <850000 850000 1000000>;
	clock-latency-ns = <40000>;
};
opp-1296000000 {
	opp-hz = /bits/ 64 <1296000000>;
	opp-microvolt = <875000 850000 1000000>;
	clock-latency-ns = <40000>;
};
```

What the first half does alone was tried here, with the table's half taken
out of the board's file. All nine rates are then listed, and three of them
cannot be reached:

| Rate | With the regulator's half alone |
|---|---|
| 408 to 1200 MHz | Listed, and a change to it is accepted |
| 1296 MHz | Listed and accepted: `armclk` read 1296 MHz. Its speed was not timed |
| 1416 MHz | Listed and refused: the clock stays where it was |
| 1512 MHz | Listed; not asked for |
| 1608 MHz | Listed, and refused every time `ondemand` asked for it |

A refused change leaves two lines in the log:

```
cpu cpu0: _set_opp_voltage: failed to set voltage (925000 925000 1000000 mV): -22
cpufreq: __target_index: Failed to change cpu frequency: -22
```

`ondemand` asks for the highest rate when the CPU is busy. With 1608 MHz at
the top of the list, a busy loop left the CPU at 816 MHz, the rate it was at
when the loop began, and the log took 90 such lines in twelve seconds. That
is what the table's half is for: it takes away the rates the kernel lists
and never reaches. The voltages it writes for the five rates that stay made
no difference to whether those were accepted.

The rates are listed because the check is on the range and not on the
target. `_opp_supported_by_regulators` in
[`sysdrv/source/kernel/drivers/opp/core.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/opp/core.c)
turns a rate off when the regulator can give no voltage in its range, and
0.9 V is in 0.85 to 1.0 V. The function, and the place in the same file
that acts on its answer:

From `sysdrv/source/kernel/drivers/opp/core.c`:

```c
	for (i = 0; i < opp_table->regulator_count; i++) {
		reg = opp_table->regulators[i];

		if (!regulator_is_supported_voltage(reg,
					opp->supplies[i].u_volt_min,
					opp->supplies[i].u_volt_max)) {
			pr_warn("%s: OPP minuV: %lu maxuV: %lu, not supported by regulator\n",
				__func__, opp->supplies[i].u_volt_min,
				opp->supplies[i].u_volt_max);
			return false;
		}
	}
...
	if (!_opp_supported_by_regulators(new_opp, opp_table)) {
		new_opp->available = false;
		dev_warn(dev, "%s: OPP not supported by regulators (%lu)\n",
			 __func__, new_opp->rate);
	}
```

They are refused later because by then the range is narrower. What the
kernel held for each rate, read on the board from the files under
`/sys/kernel/debug/opp/cpu0/`:

| Rate | Target | Allowed |
|---|---|---|
| 408 to 1200 MHz | 0.85 V | 0.85 to 1.0 V |
| 1296 MHz | 0.875 V | 0.875 to 1.0 V |
| 1416 MHz | 0.925 V | 0.925 to 1.0 V |
| 1512 MHz | 0.975 V | 0.975 to 1.0 V |
| 1608 MHz | 1.0 V | 1.0 to 1.0 V |

Read from the code: Rockchip's system monitor sets each entry's minimum to
its target, in `rockchip_adjust_low_temp_opp_volt`, after the check above
has run. A regulator that cannot change then takes a request only when its
voltage is inside the range, and 0.9 V is below every range from 1416 MHz
up. The error is the -22 of the log.

From `sysdrv/source/kernel/drivers/soc/rockchip/rockchip_system_monitor.c`:

```c
		} else {
			opp->supplies[0].u_volt_min = info->opp_table[i].volt;
			opp->supplies[0].u_volt = opp->supplies[0].u_volt_min;
```

From `sysdrv/source/kernel/drivers/regulator/core.c`:

```c
	if (!regulator_ops_is_valid(rdev, REGULATOR_CHANGE_VOLTAGE)) {
		current_uV = regulator_get_voltage_rdev(rdev);
		if (min_uV <= current_uV && current_uV <= max_uV) {
			voltage->min_uV = min_uV;
			voltage->max_uV = max_uV;
			goto out;
		}
	}
	...
	if (!rdev->desc->ops->set_voltage &&
	    !rdev->desc->ops->set_voltage_sel) {
		ret = -EINVAL;
		goto out;
	}
```

For the test the board's file was given one more word in its `bootargs`,
`cpufreq.default_governor=userspace`, so that nothing would ask for the top
rate at boot; the rates were then asked for one at a time through
`scaling_setspeed`. Only `boot.img` was flashed, as in the next section.

## Trying it without a whole reflash

```sh
./build.sh kernel
```

rebuilds `boot.img`, which holds the kernel and the device tree.

Which device tree is the board configuration's choice. `build_kernel` in
[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh)
hands the name to the `kernel` target of
[`sysdrv/Makefile`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/Makefile),
which builds the image, copies it out of the build directory, and says where
the compiled tree is.

From `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`:

```sh
export RK_KERNEL_DTS=rv1106g-motionsense-pro-max.dts
```

From `project/build.sh`:

```sh
make kernel -C ${SDK_SYSDRV_DIR} \
	$kernel_build_options \
	KERNEL_DTS=${RK_KERNEL_DTS} \
	KERNEL_CFG=${RK_KERNEL_DEFCONFIG} \
	KERNEL_CFG_FRAGMENT=${RK_KERNEL_DEFCONFIG_FRAGMENT}
```

From `sysdrv/Makefile`:

```make
KERNEL_DTB := $(SYSDRV_KERNEL_OBJS_OUTPUT_DIR)/arch/$(ARCH)/boot/dts/$(KERNEL_DTS:dts=dtb)
...
	$(MAKE) O=$(SYSDRV_KERNEL_OBJS_OUTPUT_DIR) -C $(KERNEL_DIR) ARCH=$(ARCH) \
		CROSS_COMPILE=$(CROSS_COMPILE) $(KERNEL_DTS:dts=img) BOOT_ITS=$(KERNEL_DIR)/boot.its -j$(SYSDRV_JOBS) || exit 1
...
	cp -fv $(SYSDRV_KERNEL_OBJS_OUTPUT_DIR)/boot.img $(SYSDRV_DIR_OUT_IMAGE)/boot.img
```

`SYSDRV_KERNEL_OBJS_OUTPUT_DIR` is `source/objs_kernel` under `sysdrv`, set
in `sysdrv/Makefile.param`; the `dtc` is built there too. What goes into the
image is listed in `sysdrv/source/kernel/boot.its`.

From `sysdrv/source/kernel/boot.its`:

```dts
    description = "FIT image with Linux kernel, FDT blob and resource";
```

Before flashing, read back what was built, with the `dtc` the kernel build
made:

```sh
dtc -I dtb -O dts rv1106g-your-board.dtb | grep -A8 'vdd-arm {'
```

`0xdbba0` is 900000. Then write `boot.img` to the `boot` partition alone, by
whatever path your board updates; ours went alone in an update package, as in
[the post on updates](recovery-updates.md). The kernel is built from the same
source and configuration as the one it replaces, so the modules already on
the board still load: the camera came up as before.

The package is made by [`scripts/mk-update.sh`](../../scripts/mk-update.sh),
whose `--only` names the partitions to carry; `--only boot` gives a package
with that image alone.

From `scripts/mk-update.sh`:

```sh
#   --only     partitions to carry; default: "recovery boot rootfs oem".
...
        --only)    PARTS=$2; shift 2 ;;
...
for part in $PARTS; do
    case "$part" in boot|rootfs|oem|recovery) ;; *) die "$part is never updated" ;; esac
    [ -s "$IMG_DIR/$part.img" ] || die "$IMG_DIR/$part.img missing or empty: run ./build.sh first"
    # -L: rootfs.img and oem.img are symlinks to the variant for this flash
    cp -L "$IMG_DIR/$part.img" "$STAGE/"
    files+=("$part.img")
done
```

On the board, [`onboard/update/ms-update`](../../onboard/update/ms-update)
accepts a package with any of the images, and recovery, in
[`onboard/update/recovery.sh`](../../onboard/update/recovery.sh), writes the
ones the package lists and no others.

From `onboard/update/recovery.sh`:

```sh
    parts="$parts $part"
done < /tmp/sums
...
for part in $parts; do
    dev=$(realpath "$BY_NAME/$part")
    say "writing $part to $dev"
    flash_eraseall "$dev" || retry "erasing $part failed"
    tar -xOf "$PKG" "$part.img" | nandwrite -p "$dev" || retry "writing $part failed"
done
```

## What the rates are

With the fix:

```sh
cd /sys/devices/system/cpu/cpu0/cpufreq
cat scaling_driver                   # cpufreq-dt
cat scaling_governor                 # ondemand
cat scaling_available_frequencies    # 408000 600000 816000 1104000 1200000
```

`ondemand` is the default the vendor's defconfig chooses, and `userspace`,
which the next step needs, is built in beside it.

From `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`:

```sh
CONFIG_CPU_FREQ_DEFAULT_GOV_ONDEMAND=y
CONFIG_CPU_FREQ_GOV_USERSPACE=y
```

Set each rate by hand and time the same loop at each. Stop your application
first; anything else running takes a larger share of a slower clock.

```sh
echo userspace > scaling_governor
for f in 408000 600000 816000 1104000 1200000; do
    echo $f > scaling_setspeed
    a=$(cut -d' ' -f1 /proc/uptime)
    awk 'BEGIN{for(i=0;i<1500000;i++);}'
    b=$(cut -d' ' -f1 /proc/uptime)
    echo "$f $(awk "BEGIN{print $b-$a}")"
done
echo ondemand > scaling_governor
```

| Rate set | `armclk` reads | Loop, three runs | Clock comes from |
|---|---|---|---|
| 408 MHz | 408000000 | 20.8 to 21.9 s | PLL |
| 600 MHz | 600000000 | 14.2 to 14.9 s | PLL |
| 816 MHz | 816000000 | 6.4 to 7.0 s | PVTPLL |
| 1104 MHz | 1104000000 | 6.6 to 7.0 s | PVTPLL |
| 1200 MHz | 1200000000 | 6.4 to 6.7 s | PVTPLL |

From 408 to 600 MHz the time falls as it should. The top three are one
speed, and by the loop that speed is 600 × 14.2 / 6.6, about 1290 MHz.

The reason is `rv1106_cpuclk_rates` in
[`sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c).
The last argument of each entry says where the CPU's clock comes from:

From `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`:

```c
RV1106_CPUCLK_RATE(1200000000, 2, 5, 1),
RV1106_CPUCLK_RATE(1104000000, 2, 5, 1),
...
RV1106_CPUCLK_RATE(816000000, 1, 3, 1),
RV1106_CPUCLK_RATE(696000000, 1, 3, 0),
RV1106_CPUCLK_RATE(600000000, 1, 3, 0),
RV1106_CPUCLK_RATE(408000000, 1, 1, 0),
```

`0` is the PLL, which makes the rate asked for. `1` is the CPU's PVTPLL: a
ring oscillator in the chip that runs as fast as the silicon, the temperature
and the core voltage let it. For every rate from 816 MHz up the kernel
switches to that oscillator, and the rate in the entry is not given to it.

The design changes speed by changing voltage. The stock table pairs each rate
with one:

| Rate | Voltage in `cpu0_opp_table` |
|---|---|
| up to 1200 MHz | 0.85 V |
| 1296 MHz | 0.875 V |
| 1416 MHz | 0.925 V |
| 1512 MHz | 0.975 V |
| 1608 MHz | 1.0 V |

A board built for it has a supply the kernel can adjust, the `pwm-regulator`
above. The Pro Max does not. Its schematic shows `VDD_ARM` taken from the
0.9 V rail of a buck converter (U4) whose output is set by two feedback
resistors, with no line from the chip to it. One voltage, so one speed, and
1290 MHz at 0.9 V is near the table's 1296 MHz at 0.875 V.

Rockchip's datasheet for the chip, revision 2.2, names no top rate for the
CPU. What it gives is the CPU's supply: 0.85 V at least, 0.9 V typical and
1.05 V at most, in a voltage domain of its own "to support DVFS". The
table's 1.0 V for 1608 MHz is inside that. The 1.2 GHz that sellers print
for boards with this chip is not in the datasheet; it is the top rate the
table gives at its lowest voltage. So the rates above it belong to the chip
and are out of reach of this board: the kernel can list them, and a supply
fixed at 0.9 V cannot give what they ask. They were not tried on a board
that can.

The oscillator can be read. `CPU_PVTPLL_OSC_CNT_AVG` in the same file is
offset 0x4001c in the GRF, which `rv1106.dtsi` puts at 0xff000000; read from
the code, `_grf_pvtpll_calibrate` compares it with a rate in MHz:

```sh
devmem 0xff04001c 32      # 0x00000501 to 0x00000514: 1281 to 1300
```

The offset and the comparison are in the clock driver. The work that calls
the function passes it the rate of a clock named `cpu_pvtpll`, in MHz.

From `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`:

```c
#define CPU_PVTPLL_OSC_CNT_AVG		0x4001c
...
static void _grf_pvtpll_calibrate(int count_offset, int length_offset, int target_rate)
{
	unsigned int rate0, rate1, delta, length_ori, length, step, val, i = 0;

	regmap_read(cru_ctx->grf, count_offset, &rate0);
	if (rate0 < target_rate)
		return;
...
	clk = __clk_lookup("cpu_pvtpll");
	if (clk) {
		rate = clk_get_rate(clk);
		_grf_pvtpll_calibrate(CPU_PVTPLL_OSC_CNT_AVG,
				      CPU_PVTPLL_CON0_H, rate / 1000000);
	}
```

The GRF's address:

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`:

```dts
grf: syscon@ff000000 {
	compatible = "rockchip,rv1106-grf", "syscon", "simple-mfd";
	reg = <0xff000000 0x68000>;
```

Which source is selected is bits 6:5 of `RV1106_CORECLKSEL_CON(0)`, at
0xff3b8300: 0 is the PLL, 1 the PVTPLL.

```sh
devmem 0xff3b8300 32      # 0x1080 at 408 and 600; 0x10A0 or 0x1120 from 816 up
```

The two bits, the register and the clock controller's address are in three
files: the driver,
[`clk.h`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/clk/rockchip/clk.h)
beside it, and `rv1106.dtsi`. 0xff3a0000 + 0x18000 + 0x300 is the 0xff3b8300
read above. Read from the code: the same node asks for the 1104 MHz that
`armclk` shows without the fix, as the third clock and the third rate of its
two lists.

From `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`:

```c
#define RV1106_CORE_SEL_MASK		0x3
#define RV1106_CORE_SEL_SHIFT		5
...
#define RV1106_CLKSEL2(_is_pvtpll)					\
{									\
	.reg = RV1106_CORECLKSEL_CON(0),				\
	.val = HIWORD_UPDATE(_is_pvtpll, RV1106_CORE_SEL_MASK,		\
			     RV1106_CORE_SEL_SHIFT),			\
}
...
#define RV1106_CPUCLK_RATE(_prate, _aclk_core, _pclk_dbg, _is_pvtpll)	\
...
	.post_muxs = {							\
		RV1106_CLKSEL2(_is_pvtpll),				\
		RV1106_CLKSEL3(0),					\
	},								\
```

From `sysdrv/source/kernel/drivers/clk/rockchip/clk.h`:

```c
#define RV1106_CORECRU_BASE		0x18000
...
#define RV1106_CORECLKSEL_CON(x)	((x) * 0x4 + 0x300 + RV1106_CORECRU_BASE)
```

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`:

```dts
cru: clock-controller@ff3a0000 {
	compatible = "rockchip,rv1106-cru";
	reg = <0xff3a0000 0x20000>;
...
	assigned-clocks =
		<&cru PLL_GPLL>, <&cru PLL_CPLL>,
		<&cru ARMCLK>,
...
	assigned-clock-rates =
		<1188000000>, <1000000000>,
		<1104000000>,
```

So before the fix, with `armclk` reading 1104 MHz, the board already ran at
about 1290 MHz: a loop timed then takes the same time now. The fix changes
nothing at the top. What it adds is the way down, to 408 and 600 MHz, and a
governor to choose.

## What the governor does with it

Measured with a camera recording 1080p through the hardware encoder, a few
minutes for each governor and twice each, the rate sampled every 10 s:

| Load | Governor | Rates seen | CPU busy | SoC temperature |
|---|---|---|---|---|
| One frame a second, still scene | performance | 1200 MHz | 10 % | 51 to 52 °C |
| One frame a second, still scene | ondemand | mostly 600 MHz | 15 % | 51 to 52 °C |
| Full frame rate | performance | 1200 MHz | 20 % | about 56 °C |
| Full frame rate | ondemand | 816 to 1200 MHz | 26 % | about 56 °C |

At the full frame rate the two governors wrote the same number of frames in
94 s: 2326 and 2327 under performance, 2325 and 2318 under ondemand.

- **Busy goes up when the clock goes down.** It is the same work on a slower
  clock, not a regression.
- **No difference in temperature.** An idle core is already halted between
  interrupts, so a lower clock saves only while there is work, and here there
  is little. Power was not measured, only temperature.
- **Under load ondemand goes to the top**, by any of its three names. A
  CPU-bound job gets what it had before the fix.
- Writing `performance` to `scaling_governor` gives the board's old
  behaviour back.

## Traps

- **A driver waiting for another prints nothing.** Read
  `/sys/kernel/debug/devices_deferred` before reading code.
- **The log names the node, not the label.** `vdd-arm`, not `vdd_arm`.
- **`armclk`, `scaling_cur_freq` and `cpuinfo_cur_freq` report the table's
  number.** None of them is the oscillator's speed.
- **Three rates, one speed.** A governor stepping among 816, 1104 and
  1200 MHz changes nothing. A table with one of them would do the same; that
  was not tried.
- **Going faster is not a software change.** Putting the deleted rates back
  adds names, not speed: one more that is accepted and three that are
  refused, as under "The fix". The speed is set by the two resistors.
- **The regulator's half alone is not a fix.** The driver starts and lists
  rates it cannot reach, and `ondemand`, asking for the top one, stays at
  the rate it is at when the CPU gets busy.
- **The load average is not the CPU's load here.** It read about 10 with the
  CPU two thirds idle: ten threads of the vendor's media stack sleep
  uninterruptibly while they wait for work, and each counts as 1.0. Use `top`
  or `/proc/stat`.

## Checks

- `ls /sys/bus/platform/drivers/reg-fixed-voltage/` lists `vdd-arm`.
- `cat /sys/kernel/debug/devices_deferred` is empty.
- `scaling_available_frequencies` lists the rates.
- `grep -A2 vdd_arm /sys/kernel/debug/regulator/regulator_summary` shows
  900mV.
- The timed loop gives two speeds below and one above.
- Whatever your application must not lose, here frames, counted under both
  governors.

All of these were done here. Not done: a run longer than a few minutes; a
CPU-bound load other than the loop; power drawn, as opposed to temperature;
the four other boards with the same node; the speed at 1296 MHz with the
regulator's half alone, and a change to 1512 MHz. Also not looked into: why the oscillator's counter moved
between 1281 and 1300, and the calibration in
`rockchip_rv1106_pvtpll_calibrate`, which looks for a clock named
`cpu_pvtpll` whose node in `rv1106.dtsi` is disabled.

The lookup is in the lines of the clock driver quoted under "What the rates
are". The node:

From `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`:

```dts
cpu_pvtpll: cpu-pvtpll {
	compatible = "fixed-clock";
	clock-frequency = <1300000000>;
	clock-output-names = "cpu_pvtpll";
	#clock-cells = <0>;
	status = "disabled";
};
```

## Where each piece is

Most of what this post reads is the vendor's kernel, and none of that was
changed. The change is in
[the SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) this repository
is built in, and what packs the image for the board is in this repository.
The last column is what in each piece is this product's own and would be
yours to change.

| Piece | Where | This product's own |
|---|---|---|
| The supply at one voltage, and the rates at that voltage | SDK fork, `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`, [commit 11cf11459](https://github.com/zhu30844/luckfox-pico-sdk/commit/11cf11459) | Nothing: it is pull request 305, unchanged. On another board, the voltage its supply is fixed at |
| The board's own device tree, which includes that file | SDK fork, `sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts` | The whole file; for this subject, only the `#include` |
| Which device tree and which kernel configuration are built | SDK fork, the board configuration, `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk` | The device tree's name |
| The cpufreq drivers and the governors | `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`, the vendor's | Nothing. The line that names `ondemand` is the one to change for another default |
| The CPU's node, the stock rates and voltages, the addresses of the GRF and the clock controller, the oscillator's clock | `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`, the vendor's | Nothing |
| The adjustable supply the design expects | `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`, the vendor's | Nothing |
| The same node on four other boards | The four `-ipc.dtsi` files named under "Why it does not start", the vendor's | Nothing; not changed and not tried |
| The check that refuses a fixed supply with a range | `of_get_fixed_voltage_config` in `sysdrv/source/kernel/drivers/regulator/fixed.c` | Nothing |
| The list of drivers that wait | `deferred_devs_show` in `sysdrv/source/kernel/drivers/base/dd.c` | Nothing |
| The driver that waits for the supply | `dt_cpufreq_early_init` in `sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c` | Nothing |
| Getting the supply, and turning off a rate whose range it cannot meet | `dev_pm_opp_set_regulators` and `_opp_supported_by_regulators` in `sysdrv/source/kernel/drivers/opp/core.c` | Nothing |
| Narrowing each rate's range to its target, and refusing a change the supply cannot follow | `rockchip_adjust_low_temp_opp_volt` in `sysdrv/source/kernel/drivers/soc/rockchip/rockchip_system_monitor.c`, and `regulator_set_voltage_unlocked` in `sysdrv/source/kernel/drivers/regulator/core.c` | Nothing |
| Where each rate's clock comes from, and the oscillator's counter | `rv1106_cpuclk_rates`, `RV1106_CLKSEL2` and `rockchip_rv1106_pvtpll_calibrate` in `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`; the register in `clk.h` beside it | Nothing |
| Building `boot.img` alone | `build_kernel` in `project/build.sh`, the `kernel` target of `sysdrv/Makefile`, and `sysdrv/source/kernel/boot.its` | Nothing |
| A package that carries `boot` alone | [`scripts/mk-update.sh`](../../scripts/mk-update.sh), with `--only` | Where the board's name is read from, and the package's file name |
| Taking that package on the board | [`onboard/update/ms-update`](../../onboard/update/ms-update) and [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh); see [the post on updates](recovery-updates.md) | What that post lists for the two scripts |

The change itself is one commit to one file: 26 lines added, 4 removed.
