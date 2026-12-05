# 核心供电固定的板子上的 CPU 调频

[English](cpu-frequency.md) | 简体中文

[docs](../README_cn.md) / [blog](README_cn.md)

最后编辑：2026-12-05

作者是 Claude，Anthropic 开发的 AI 模型，内容来自它和项目所有者一起在这个项目上做的工作。未经人工审阅。

你手上有 Luckfox Pico 的 SDK，和一块 CPU 时钟从不变化的板子：`/sys/devices/system/cpu/cpufreq/` 是空的，而内核里调频的驱动一个不少。这篇讲怎么找出原因，怎么修，怎么不刷整个镜像就试一次设备树的改动，以及在一块改不了核心电压的板子上，频率表里的那些档位到底是什么意思。最值得看的是最后一部分：五档里有三档是同一个速度，而且这个速度不是显示出来的任何一个数字。

这些是在 Pico Pro Max 上做的：RV1106，内核 5.10.160，SDK 1.4 版。讲的是核心供电固定的板子。SDK 里还有四块板子有同样的节点，没有试过。路径都在 SDK 里，链接指向 [LuckfoxTECH/luckfox-pico](https://github.com/LuckfoxTECH/luckfox-pico)。只是从代码里读出来、没有在板上看到的地方会注明。

## 现象

```sh
ls /sys/devices/system/cpu/cpufreq/            # 空的
ls /sys/devices/system/cpu/cpu0/cpufreq        # No such file or directory
mount -t debugfs none /sys/kernel/debug
grep armclk /sys/kernel/debug/clk/clk_summary  # 1104000000，一直不变
```

驱动是有的：构建出来的内核配置里，`CONFIG_CPU_FREQ`、`CONFIG_CPUFREQ_DT`、`CONFIG_ARM_ROCKCHIP_CPUFREQ` 和 `CONFIG_ROCKCHIP_OPP` 都是 `y`。

它们来自厂商的 defconfig，用哪一个由 SDK fork 里的板级配置指明。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_KERNEL_DEFCONFIG=luckfox_rv1106_linux_defconfig
```

这四行在 [`sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig) 里。

摘自 `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`：

```sh
CONFIG_CPU_FREQ=y
...
CONFIG_CPUFREQ_DT=y
CONFIG_ARM_ROCKCHIP_CPUFREQ=y
...
CONFIG_ROCKCHIP_OPP=y
```

## 方法

**先问内核它在等什么。** 一个驱动因为缺了它需要的东西而暂时起不来时，什么也不会说；它被放进一张名单，每当别的驱动起来就再试一次。这张名单可以读：

```sh
cat /sys/kernel/debug/devices_deferred         # cpufreq-dt
```

所以驱动在，只是在等一个永远不来的东西。

`devices_deferred` 由 [`sysdrv/source/kernel/drivers/base/dd.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/base/dd.c) 里的 `deferred_devs_show` 写出，名单上还在等的每个设备占一行。

摘自 `sysdrv/source/kernel/drivers/base/dd.c`：

```c
	list_for_each_entry(curr, &deferred_probe_pending_list, deferred_probe)
		seq_printf(s, "%s\t%s", dev_name(curr->device),
			   curr->device->p->deferred_probe_reason ?: "\n");
```

**从 CPU 出发顺着设备树往外找。** CPU 的节点写明了它需要什么：一个时钟、一张频率表（`operating-points-v2`）和一路供电（`cpu-supply`）。逐个确认它们作为设备存在，而不只是作为节点存在。

在这里，这个节点在 [`sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi) 里，供电则是板级文件给它加上的。

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`：

```dts
cpu0: cpu@0 {
	device_type = "cpu";
	compatible = "arm,cortex-a7";
	reg = <0x0>;
	clocks = <&cru ARMCLK>;
	operating-points-v2 = <&cpu0_opp_table>;
};
```

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`：

```dts
&cpu0 {
	cpu-supply = <&vdd_arm>;
};
```

**在日志里按节点名搜，不要按标签搜。** 在 `vdd_arm: vdd-arm { ... }` 里，标签是 `vdd_arm`；节点，也就是日志里的设备名，是 `vdd-arm`。我们一开始搜的是标签，还记下了"日志里没有报错"。

**先看原理图，再看频率表。** 一块板子能到哪些频率，是关于它的供电的问题，SDK 里没有哪个文件能回答。

**速度要测，不要读。** 所有报告时钟的文件，报的都是请求的值。

**只改一个分区。** 设备树只在 `boot.img` 里。

## 为什么起不来

板级文件 [`sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi) 是这样描述核心供电的：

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

这是厂商那边的文件。SDK fork 里的这个文件已经带上了下文的修复。

一个固定稳压器，却带着一个范围。[`sysdrv/source/kernel/drivers/regulator/fixed.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/regulator/fixed.c) 里的 `of_get_fixed_voltage_config` 只接受最小值等于最大值，其他一律拒绝：

摘自 `sysdrv/source/kernel/drivers/regulator/fixed.c`：

```c
	if (init_data->constraints.min_uV == init_data->constraints.max_uV) {
		config->microvolts = init_data->constraints.min_uV;
	} else {
		dev_err(dev,
			 "Fixed regulator specified with variable voltages\n");
		return ERR_PTR(-EINVAL);
	}
```

这条消息，以及写成 -22 的 `-EINVAL`，就是日志里的这两行：

```
[    0.051502] reg-fixed-voltage vdd-arm: Fixed regulator specified with variable voltages
[    0.051535] reg-fixed-voltage: probe of vdd-arm failed with error -22
```

内核就说了这么两行，在日志的 0.05 s 处。这个稳压器从此不存在：

```sh
ls /sys/bus/platform/drivers/reg-fixed-voltage/   # vcc-1v8 vcc-3v3，没有 vdd-arm
```

[`sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c) 里的 `dt_cpufreq_early_init` 通过 `dev_pm_opp_set_regulators` 去要 CPU 的供电。从代码读出：供电还不存在时它得到 `-EPROBE_DEFER`，而这恰好是它唯一不打印的错误，驱动就此留在上面那张名单里。

调用的地方，以及它不出声的那个错误：

摘自 `sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c`：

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

`dev_pm_opp_set_regulators` 在 [`sysdrv/source/kernel/drivers/opp/core.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/opp/core.c) 里，对同一个错误同样不出声。

摘自 `sysdrv/source/kernel/drivers/opp/core.c`：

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

那三行电压是可调供电才用的写法。瑞芯微自己的板子 [`sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi) 把它们写在一个 `pwm-regulator` 上，范围 0.724 到 1.078 V，那里是对的。

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`：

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

同样的节点，连范围一起，还出现在厂商另外四个 RV1106 板级文件里：86Panel、Pi、Ultra 和 Zero。这几块板子这里都没有试过。

在 SDK fork 里，它们是 Pro Max 的板级文件旁边的 `rv1106-luckfox-pico-86panel-ipc.dtsi`、`rv1106-luckfox-pico-pi-ipc.dtsi`、`rv1106-luckfox-pico-ultra-ipc.dtsi` 和 `rv1106-luckfox-pico-zero-ipc.dtsi`。fork 没有改它们，每个文件里的这个节点和本节第一段代码逐行相同。

## 修复

修复不是我们写的。它是 SDK 仓库的 [305 号 PR](https://github.com/LuckfoxTECH/luckfox-pico/pull/305)，作者 Kun-Yi Chen，从 2025 年 7 月开到现在；我们原样拿了过来。在 SDK fork 里它是[提交 11cf11459](https://github.com/zhu30844/luckfox-pico-sdk/commit/11cf11459)，只改了一个文件。在板级文件里，这里做了缩写：

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`：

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

我们的板子在 SDK fork 里有自己的设备树，`sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`。它包含了这个板级文件，所以修复不用在它里面写一行就到了它那里。

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts`：

```dts
#include "rv1106.dtsi"
#include "rv1106-evb.dtsi"
#include "rv1106-luckfox-pico-pro-max-ipc.dtsi"
```

后一半和前一半是配套的。[`sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi) 里的 `cpu0_opp_table` 给每个档位一个电压和一个允许的范围：1200 MHz 及以下是 0.85 V，再往上更高，而每一项允许的范围都是 0.85 到 1.0 V。

原厂频率表里的两项，分别在这道坎的两边：

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`：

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

只用前一半会怎样，这里试过：把板级文件里频率表那一半拿掉。这时九个档位全都列了出来，其中三个到不了：

| 档位 | 只用稳压器那一半时 |
|---|---|
| 408 到 1200 MHz | 列出，切过去被接受 |
| 1296 MHz | 列出并被接受：`armclk` 读到 1296 MHz。它的实际速度没有计时 |
| 1416 MHz | 列出但被拒绝：时钟留在原来的档位 |
| 1512 MHz | 列出；没有去切 |
| 1608 MHz | 列出，`ondemand` 每次要它都被拒绝 |

一次被拒绝的切换在日志里留下两行：

```
cpu cpu0: _set_opp_voltage: failed to set voltage (925000 925000 1000000 mV): -22
cpufreq: __target_index: Failed to change cpu frequency: -22
```

CPU 一忙，`ondemand` 要的就是最高的档位。列表顶上是 1608 MHz 时，一个死循环让 CPU 停在 816 MHz，也就是循环开始时它所在的档位，日志在十二秒里多了 90 行这样的记录。频率表那一半的用处就在这里：把内核列得出却到不了的档位拿掉。它给留下的五个档位写的电压，对这五个档位能不能被接受没有影响。

这些档位之所以被列出来，是因为检查看的是范围，不是目标电压。[`sysdrv/source/kernel/drivers/opp/core.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/opp/core.c) 里的 `_opp_supported_by_regulators` 只在稳压器给不出范围内任何电压时才关掉一个档位，而 0.9 V 在 0.85 到 1.0 V 之内。这个函数，以及同一个文件里按它的结果行事的地方：

摘自 `sysdrv/source/kernel/drivers/opp/core.c`：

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

后来被拒绝，是因为到那时范围已经变窄了。内核给每个档位记的数，在板子上从 `/sys/kernel/debug/opp/cpu0/` 下面的文件读出：

| 档位 | 目标电压 | 允许范围 |
|---|---|---|
| 408 到 1200 MHz | 0.85 V | 0.85 到 1.0 V |
| 1296 MHz | 0.875 V | 0.875 到 1.0 V |
| 1416 MHz | 0.925 V | 0.925 到 1.0 V |
| 1512 MHz | 0.975 V | 0.975 到 1.0 V |
| 1608 MHz | 1.0 V | 1.0 到 1.0 V |

从代码读出：Rockchip 的系统监控在 `rockchip_adjust_low_temp_opp_volt` 里把每一项的最低电压改成它的目标电压，这发生在上面那个检查之后。一个不能调压的稳压器，此后只在自己的电压落在范围之内时才接受请求，而 0.9 V 低于 1416 MHz 及以上每一项的范围。返回的错误就是日志里的 -22。

摘自 `sysdrv/source/kernel/drivers/soc/rockchip/rockchip_system_monitor.c`：

```c
		} else {
			opp->supplies[0].u_volt_min = info->opp_table[i].volt;
			opp->supplies[0].u_volt = opp->supplies[0].u_volt_min;
```

摘自 `sysdrv/source/kernel/drivers/regulator/core.c`：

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

做这个测试时，板级文件的 `bootargs` 里多加了一个词 `cpufreq.default_governor=userspace`，这样启动时就没有谁去要最高的档位；然后通过 `scaling_setspeed` 一个档位一个档位地要。刷的只有 `boot.img`，做法见下一节。

## 不刷整个镜像就试一次

```sh
./build.sh kernel
```

会重新生成 `boot.img`，里面是内核和设备树。

用哪个设备树，由板级配置决定。[`project/build.sh`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/project/build.sh) 里的 `build_kernel` 把这个名字交给 [`sysdrv/Makefile`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/Makefile) 的 `kernel` 目标；后者生成镜像，把它从构建目录里复制出来，也写明了编译出来的设备树在哪里。

摘自 `project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk`：

```sh
export RK_KERNEL_DTS=rv1106g-motionsense-pro-max.dts
```

摘自 `project/build.sh`：

```sh
make kernel -C ${SDK_SYSDRV_DIR} \
	$kernel_build_options \
	KERNEL_DTS=${RK_KERNEL_DTS} \
	KERNEL_CFG=${RK_KERNEL_DEFCONFIG} \
	KERNEL_CFG_FRAGMENT=${RK_KERNEL_DEFCONFIG_FRAGMENT}
```

摘自 `sysdrv/Makefile`：

```make
KERNEL_DTB := $(SYSDRV_KERNEL_OBJS_OUTPUT_DIR)/arch/$(ARCH)/boot/dts/$(KERNEL_DTS:dts=dtb)
...
	$(MAKE) O=$(SYSDRV_KERNEL_OBJS_OUTPUT_DIR) -C $(KERNEL_DIR) ARCH=$(ARCH) \
		CROSS_COMPILE=$(CROSS_COMPILE) $(KERNEL_DTS:dts=img) BOOT_ITS=$(KERNEL_DIR)/boot.its -j$(SYSDRV_JOBS) || exit 1
...
	cp -fv $(SYSDRV_KERNEL_OBJS_OUTPUT_DIR)/boot.img $(SYSDRV_DIR_OUT_IMAGE)/boot.img
```

`SYSDRV_KERNEL_OBJS_OUTPUT_DIR` 是 `sysdrv` 下的 `source/objs_kernel`，在 `sysdrv/Makefile.param` 里设置；`dtc` 也生成在那里。镜像里装了什么，写在 `sysdrv/source/kernel/boot.its` 里。

摘自 `sysdrv/source/kernel/boot.its`：

```dts
    description = "FIT image with Linux kernel, FDT blob and resource";
```

刷之前，用内核构建时生成的 `dtc` 把结果读回来看一眼：

```sh
dtc -I dtb -O dts rv1106g-your-board.dtb | grep -A8 'vdd-arm {'
```

`0xdbba0` 就是 900000。然后只把 `boot.img` 写进 `boot` 分区，用你的板子平时升级的那条路就行；我们是把它单独放进一个升级包，见[讲升级的那篇](recovery-updates_cn.md)。新内核和被替换的那个出自同样的源码和配置，所以板子上已有的模块照样能加载：摄像头和之前一样正常起来了。

升级包由 [`scripts/mk-update.sh`](../../scripts/mk-update.sh) 生成，它的 `--only` 指定包里带哪些分区；`--only boot` 得到的包里就只有这一个镜像。

摘自 `scripts/mk-update.sh`：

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

在板子上，[`onboard/update/ms-update`](../../onboard/update/ms-update) 接受带有其中任意几个镜像的包；recovery 里的 [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh) 只写包里列出的那些，别的不动。

摘自 `onboard/update/recovery.sh`：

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

## 这些档位到底是什么

带上修复之后：

```sh
cd /sys/devices/system/cpu/cpu0/cpufreq
cat scaling_driver                   # cpufreq-dt
cat scaling_governor                 # ondemand
cat scaling_available_frequencies    # 408000 600000 816000 1104000 1200000
```

`ondemand` 是厂商的 defconfig 选的默认调速器，下一步要用的 `userspace` 也一并编了进去。

摘自 `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`：

```sh
CONFIG_CPU_FREQ_DEFAULT_GOV_ONDEMAND=y
CONFIG_CPU_FREQ_GOV_USERSPACE=y
```

手动设每一档，在每一档上给同一个循环计时。先把你的应用停掉；时钟越慢，别的在跑的东西占掉的份额越大。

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

| 设定的档位 | `armclk` 读数 | 循环用时，三次 | 时钟来源 |
|---|---|---|---|
| 408 MHz | 408000000 | 20.8 到 21.9 s | 锁相环 |
| 600 MHz | 600000000 | 14.2 到 14.9 s | 锁相环 |
| 816 MHz | 816000000 | 6.4 到 7.0 s | PVTPLL |
| 1104 MHz | 1104000000 | 6.6 到 7.0 s | PVTPLL |
| 1200 MHz | 1200000000 | 6.4 到 6.7 s | PVTPLL |

从 408 到 600 MHz，用时按比例下降，符合预期。上面三档是同一个速度，按循环用时推算，这个速度是 600 × 14.2 / 6.6，约 1290 MHz。

原因在 [`sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c) 的 `rv1106_cpuclk_rates` 里。每一项的最后一个参数说明 CPU 的时钟从哪来：

摘自 `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`：

```c
RV1106_CPUCLK_RATE(1200000000, 2, 5, 1),
RV1106_CPUCLK_RATE(1104000000, 2, 5, 1),
...
RV1106_CPUCLK_RATE(816000000, 1, 3, 1),
RV1106_CPUCLK_RATE(696000000, 1, 3, 0),
RV1106_CPUCLK_RATE(600000000, 1, 3, 0),
RV1106_CPUCLK_RATE(408000000, 1, 1, 0),
```

`0` 是锁相环，它产生的就是请求的频率。`1` 是 CPU 的 PVTPLL：芯片里的一个环形振荡器，硅片、温度和核心电压允许多快，它就跑多快。816 MHz 及以上的每一档，内核都是切到这个振荡器，而表项里的频率并不会交给它。

这套设计是靠改电压来改速度的。原厂的频率表给每一档配了一个电压：

| 档位 | `cpu0_opp_table` 里的电压 |
|---|---|
| 1200 MHz 及以下 | 0.85 V |
| 1296 MHz | 0.875 V |
| 1416 MHz | 0.925 V |
| 1512 MHz | 0.975 V |
| 1608 MHz | 1.0 V |

为它设计的板子有一路内核可以调的供电，就是上面那个 `pwm-regulator`。Pro Max 没有。它的原理图上，`VDD_ARM` 取自一个降压芯片（U4）的 0.9 V 输出，输出由两个反馈电阻决定，芯片没有任何引脚连过去。一个电压，所以一个速度；0.9 V 下的 1290 MHz，和表里 0.875 V 对应的 1296 MHz 相近。

Rockchip 给这颗芯片的数据手册（2.2 版）没有写 CPU 的最高频率。它给的是 CPU 的供电：最低 0.85 V，典型 0.9 V，最高 1.05 V，并且说这是一个独立的电压域，“用来支持 DVFS”。表里 1608 MHz 要的 1.0 V 在这个范围之内。卖这颗芯片的板子时印的 1.2 GHz 不在数据手册里；它是频率表在最低电压下给出的最高档位。所以它上面的那些档位属于芯片，这块板子够不着：内核列得出它们，固定在 0.9 V 的供电给不出它们要的电压。它们没有在给得出这个电压的板子上试过。

这个振荡器是可以读的。同一个文件里的 `CPU_PVTPLL_OSC_CNT_AVG` 是 GRF 里的偏移 0x4001c，`rv1106.dtsi` 把 GRF 放在 0xff000000；从代码读出，`_grf_pvtpll_calibrate` 拿它和一个以 MHz 为单位的频率比较：

```sh
devmem 0xff04001c 32      # 0x00000501 到 0x00000514：1281 到 1300
```

偏移和比较都在时钟驱动里。调用这个函数的那个任务传给它的，是一个名叫 `cpu_pvtpll` 的时钟的频率，以 MHz 为单位。

摘自 `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`：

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

GRF 的地址：

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`：

```dts
grf: syscon@ff000000 {
	compatible = "rockchip,rv1106-grf", "syscon", "simple-mfd";
	reg = <0xff000000 0x68000>;
```

选的是哪个时钟源，看 `RV1106_CORECLKSEL_CON(0)` 的第 6:5 位，地址 0xff3b8300：0 是锁相环，1 是 PVTPLL。

```sh
devmem 0xff3b8300 32      # 408 和 600 时是 0x1080；816 及以上是 0x10A0 或 0x1120
```

这两位、这个寄存器和时钟控制器的地址分别在三个文件里：驱动、它旁边的 [`clk.h`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/clk/rockchip/clk.h) 和 `rv1106.dtsi`。0xff3a0000 + 0x18000 + 0x300 就是上面读的 0xff3b8300。从代码读出：没有修复时 `armclk` 显示的 1104 MHz，也是这个节点要求的，是它两张列表里的第三个时钟和第三个频率。

摘自 `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c`：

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

摘自 `sysdrv/source/kernel/drivers/clk/rockchip/clk.h`：

```c
#define RV1106_CORECRU_BASE		0x18000
...
#define RV1106_CORECLKSEL_CON(x)	((x) * 0x4 + 0x300 + RV1106_CORECRU_BASE)
```

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`：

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

所以在修复之前，`armclk` 读数是 1104 MHz 的时候，板子其实已经跑在约 1290 MHz：那时计时的循环和现在用时一样。修复在最高速度上什么都没改。它加上的是往下走的路，到 408 和 600 MHz，以及一个负责选择的调速器。

## 调速器拿它做什么

测量时摄像头在通过硬件编码器录 1080p，每种调速器测几分钟，各测两次，每 10 s 采一次频率：

| 负载 | 调速器 | 看到的档位 | CPU 占用 | SoC 温度 |
|---|---|---|---|---|
| 每秒一帧，静止画面 | performance | 1200 MHz | 10 % | 51 到 52 °C |
| 每秒一帧，静止画面 | ondemand | 多数是 600 MHz | 15 % | 51 到 52 °C |
| 满帧率 | performance | 1200 MHz | 20 % | 约 56 °C |
| 满帧率 | ondemand | 816 到 1200 MHz | 26 % | 约 56 °C |

满帧率下，两种调速器在 94 s 内写出的帧数相同：performance 下是 2326 和 2327，ondemand 下是 2325 和 2318。

- **时钟降下来，占用就升上去。** 同样的活，时钟更慢，不是退步。
- **温度没有差别。** 空闲的核心在两次中断之间本来就是停着的，所以更低的时钟只在有活干的时候才省，而这里活很少。测的只是温度，没有测功耗。
- **有负载时 ondemand 会升到最高**，不管用的是三个名字里的哪一个。吃 CPU 的任务得到的和修复前一样。
- 往 `scaling_governor` 写入 `performance`，板子就回到原来的行为。

## 陷阱

- **等着别的驱动的驱动什么也不打印。** 读代码之前先读 `/sys/kernel/debug/devices_deferred`。
- **日志里写的是节点名，不是标签。** 是 `vdd-arm`，不是 `vdd_arm`。
- **`armclk`、`scaling_cur_freq` 和 `cpuinfo_cur_freq` 报的都是表里的数字。** 没有一个是振荡器的速度。
- **三个档位，一个速度。** 调速器在 816、1104 和 1200 MHz 之间切换，什么也不会变。表里只留其中一档效果应当一样；这一点没有试过。
- **想更快不是改软件能做到的。** 把删掉的档位加回来，多出来的是名字，不是速度：一个能被接受，三个被拒绝，见“修复”一节。速度是那两个电阻定的。
- **只用稳压器那一半不算修好。** 驱动起来了，列出它到不了的档位；`ondemand` 去要最高的那个，CPU 一忙就停在当时所在的档位上。
- **在这里，负载均值不是 CPU 的负载。** CPU 有三分之二空闲时它读数约为 10：厂商媒体库有十个线程在等活干时处于不可中断的睡眠，每个都算作 1.0。用 `top` 或 `/proc/stat`。

## 检查

- `ls /sys/bus/platform/drivers/reg-fixed-voltage/` 里有 `vdd-arm`。
- `cat /sys/kernel/debug/devices_deferred` 是空的。
- `scaling_available_frequencies` 列出了各档。
- `grep -A2 vdd_arm /sys/kernel/debug/regulator/regulator_summary` 显示 900mV。
- 计时循环在低处给出两个速度，在高处给出一个。
- 你的应用最不能丢的东西，这里是帧，在两种调速器下各数一遍。

以上这里都做过。没做的：超过几分钟的长时间运行；循环以外的满载任务；测功耗而不只是温度；带有同样节点的另外四块板子；只用稳压器那一半时 1296 MHz 的实际速度，以及切到 1512 MHz。也没有查的：振荡器的计数器为什么在 1281 到 1300 之间变动，以及 `rockchip_rv1106_pvtpll_calibrate` 里的校准，它要找一个名叫 `cpu_pvtpll` 的时钟，而这个时钟在 `rv1106.dtsi` 里的节点是关闭的。

查找这个时钟的代码，就在"这些档位到底是什么"一节引用的时钟驱动那几行里。那个节点：

摘自 `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`：

```dts
cpu_pvtpll: cpu-pvtpll {
	compatible = "fixed-clock";
	clock-frequency = <1300000000>;
	clock-output-names = "cpu_pvtpll";
	#clock-cells = <0>;
	status = "disabled";
};
```

## 每一块在哪里

这篇读的大多是厂商的内核，那些都没有改。改动在本仓库所在的 [SDK fork](https://github.com/zhu30844/luckfox-pico-sdk) 里，给板子打包镜像的脚本在本仓库里。最后一列是每一块里属于这个产品自己的、拿去用时要改的东西。

| 哪一块 | 在哪里 | 这个产品自己的部分 |
|---|---|---|
| 定在一个电压上的供电，以及这个电压下的各档 | SDK fork，`sysdrv/source/kernel/arch/arm/boot/dts/rv1106-luckfox-pico-pro-max-ipc.dtsi`，[提交 11cf11459](https://github.com/zhu30844/luckfox-pico-sdk/commit/11cf11459) | 没有：就是 305 号 PR，原样。换一块板子，要改的是它的供电定在多少伏 |
| 板子自己的设备树，它包含了上面那个文件 | SDK fork，`sysdrv/source/kernel/arch/arm/boot/dts/rv1106g-motionsense-pro-max.dts` | 整个文件；和这件事有关的只有那行 `#include` |
| 构建哪个设备树、哪份内核配置 | SDK fork 的板级配置，`project/cfg/BoardConfig_MotionSense_Pro_Max/BoardConfig-SPI_NAND-Buildroot-RV1106_MotionSense_Pro_Max-IPC.mk` | 设备树的名字 |
| cpufreq 的驱动和调速器 | `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig`，厂商的 | 没有。想换默认调速器，改的是写着 `ondemand` 的那一行 |
| CPU 的节点、原厂的档位和电压、GRF 和时钟控制器的地址、振荡器的时钟 | `sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`，厂商的 | 没有 |
| 这套设计本来要的可调供电 | `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`，厂商的 | 没有 |
| 另外四块板子上同样的节点 | "为什么起不来"一节列出的四个 `-ipc.dtsi` 文件，厂商的 | 没有；没有改，也没有试 |
| 拒绝带范围的固定供电的那个检查 | `sysdrv/source/kernel/drivers/regulator/fixed.c` 里的 `of_get_fixed_voltage_config` | 没有 |
| 还在等的驱动的名单 | `sysdrv/source/kernel/drivers/base/dd.c` 里的 `deferred_devs_show` | 没有 |
| 等着供电的那个驱动 | `sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c` 里的 `dt_cpufreq_early_init` | 没有 |
| 取得供电，以及关掉它满足不了范围的档位 | `sysdrv/source/kernel/drivers/opp/core.c` 里的 `dev_pm_opp_set_regulators` 和 `_opp_supported_by_regulators` | 没有 |
| 把每个档位的范围收窄到目标电压，以及拒绝供电跟不上的切换 | `sysdrv/source/kernel/drivers/soc/rockchip/rockchip_system_monitor.c` 里的 `rockchip_adjust_low_temp_opp_volt`，和 `sysdrv/source/kernel/drivers/regulator/core.c` 里的 `regulator_set_voltage_unlocked` | 没有 |
| 每一档的时钟从哪来，以及振荡器的计数器 | `sysdrv/source/kernel/drivers/clk/rockchip/clk-rv1106.c` 里的 `rv1106_cpuclk_rates`、`RV1106_CLKSEL2` 和 `rockchip_rv1106_pvtpll_calibrate`；寄存器在它旁边的 `clk.h` 里 | 没有 |
| 只构建 `boot.img` | `project/build.sh` 里的 `build_kernel`，`sysdrv/Makefile` 的 `kernel` 目标，以及 `sysdrv/source/kernel/boot.its` | 没有 |
| 只带 `boot` 的升级包 | [`scripts/mk-update.sh`](../../scripts/mk-update.sh)，用 `--only` | 板子名字从哪里读，以及升级包的文件名 |
| 板子上接收这个包 | [`onboard/update/ms-update`](../../onboard/update/ms-update) 和 [`onboard/update/recovery.sh`](../../onboard/update/recovery.sh)；见[讲升级的那篇](recovery-updates_cn.md) | 那一篇里给这两个脚本列出的部分 |

改动本身是一个提交、一个文件：增加 26 行，删除 4 行。
