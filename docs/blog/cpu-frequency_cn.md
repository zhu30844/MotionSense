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

## 方法

**先问内核它在等什么。** 一个驱动因为缺了它需要的东西而暂时起不来时，什么也不会说；它被放进一张名单，每当别的驱动起来就再试一次。这张名单可以读：

```sh
cat /sys/kernel/debug/devices_deferred         # cpufreq-dt
```

所以驱动在，只是在等一个永远不来的东西。

**从 CPU 出发顺着设备树往外找。** CPU 的节点写明了它需要什么：一个时钟、一张频率表（`operating-points-v2`）和一路供电（`cpu-supply`）。逐个确认它们作为设备存在，而不只是作为节点存在。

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

一个固定稳压器，却带着一个范围。[`sysdrv/source/kernel/drivers/regulator/fixed.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/regulator/fixed.c) 里的 `of_get_fixed_voltage_config` 只接受最小值等于最大值，其他一律拒绝：

```
[    0.051502] reg-fixed-voltage vdd-arm: Fixed regulator specified with variable voltages
[    0.051535] reg-fixed-voltage: probe of vdd-arm failed with error -22
```

内核就说了这么两行，在日志的 0.05 s 处。这个稳压器从此不存在：

```sh
ls /sys/bus/platform/drivers/reg-fixed-voltage/   # vcc-1v8 vcc-3v3，没有 vdd-arm
```

[`sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/cpufreq/cpufreq-dt.c) 里的 `dt_cpufreq_early_init` 通过 `dev_pm_opp_set_regulators` 去要 CPU 的供电。从代码读出：供电还不存在时它得到 `-EPROBE_DEFER`，而这恰好是它唯一不打印的错误，驱动就此留在上面那张名单里。

那三行电压是可调供电才用的写法。瑞芯微自己的板子 [`sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb-v10.dtsi) 把它们写在一个 `pwm-regulator` 上，范围 0.724 到 1.078 V，那里是对的。

同样的节点，连范围一起，还出现在厂商另外四个 RV1106 板级文件里：86Panel、Pi、Ultra 和 Zero。这几块板子这里都没有试过。

## 修复

修复不是我们写的。它是 SDK 仓库的 [305 号 PR](https://github.com/LuckfoxTECH/luckfox-pico/pull/305)，作者 Kun-Yi Chen，从 2025 年 7 月开到现在；我们原样拿了过来。在板级文件里，这里做了缩写：

```dts
vdd_arm: vdd-arm {
	compatible = "regulator-fixed";
	regulator-name = "vdd_arm";
	regulator-always-on;
	regulator-boot-on;
	regulator-min-microvolt = <900000>;
	regulator-max-microvolt = <900000>;
};

&cpu0_opp_table {
	opp-408000000  { opp-microvolt = <900000 900000 900000>; };
	opp-600000000  { opp-microvolt = <900000 900000 900000>; };
	opp-816000000  { opp-microvolt = <900000 900000 900000>; };
	opp-1104000000 { opp-microvolt = <900000 900000 900000>; };
	opp-1200000000 { opp-microvolt = <900000 900000 900000>; };
	/delete-node/ opp-1296000000;
	/delete-node/ opp-1416000000;
	/delete-node/ opp-1512000000;
	/delete-node/ opp-1608000000;
};
```

后一半和前一半是配套的。[`sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/arch/arm/boot/dts/rv1106.dtsi) 里的 `cpu0_opp_table` 在 1200 MHz 及以下要求 0.85 V，再往上要求更高。从代码读出：[`sysdrv/source/kernel/drivers/opp/core.c`](https://github.com/LuckfoxTECH/luckfox-pico/blob/main/sysdrv/source/kernel/drivers/opp/core.c) 里的 `_opp_supported_by_regulators` 会关掉稳压器给不出对应电压的档位，而一个 0.9 V 的稳压器只给得出 0.9 V。我们只试过两半一起用。

## 不刷整个镜像就试一次

```sh
./build.sh kernel
```

会重新生成 `boot.img`，里面是内核和设备树。刷之前，用内核构建时生成的 `dtc` 把结果读回来看一眼：

```sh
dtc -I dtb -O dts rv1106g-your-board.dtb | grep -A8 'vdd-arm {'
```

`0xdbba0` 就是 900000。然后只把 `boot.img` 写进 `boot` 分区，用你的板子平时升级的那条路就行；我们是把它单独放进一个升级包，见[讲升级的那篇](recovery-updates_cn.md)。新内核和被替换的那个出自同样的源码和配置，所以板子上已有的模块照样能加载：摄像头和之前一样正常起来了。

## 这些档位到底是什么

带上修复之后：

```sh
cd /sys/devices/system/cpu/cpu0/cpufreq
cat scaling_driver                   # cpufreq-dt
cat scaling_governor                 # ondemand
cat scaling_available_frequencies    # 408000 600000 816000 1104000 1200000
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

这个振荡器是可以读的。同一个文件里的 `CPU_PVTPLL_OSC_CNT_AVG` 是 GRF 里的偏移 0x4001c，`rv1106.dtsi` 把 GRF 放在 0xff000000；从代码读出，`_grf_pvtpll_calibrate` 拿它和一个以 MHz 为单位的频率比较：

```sh
devmem 0xff04001c 32      # 0x00000501 到 0x00000514：1281 到 1300
```

选的是哪个时钟源，看 `RV1106_CORECLKSEL_CON(0)` 的第 6:5 位，地址 0xff3b8300：0 是锁相环，1 是 PVTPLL。

```sh
devmem 0xff3b8300 32      # 408 和 600 时是 0x1080；816 及以上是 0x10A0 或 0x1120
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
- **想更快不是改软件能做到的。** 把删掉的档位加回来，多出来的是名字，不是速度。速度是那两个电阻定的。
- **在这里，负载均值不是 CPU 的负载。** CPU 有三分之二空闲时它读数约为 10：厂商媒体库有十个线程在等活干时处于不可中断的睡眠，每个都算作 1.0。用 `top` 或 `/proc/stat`。

## 检查

- `ls /sys/bus/platform/drivers/reg-fixed-voltage/` 里有 `vdd-arm`。
- `cat /sys/kernel/debug/devices_deferred` 是空的。
- `scaling_available_frequencies` 列出了各档。
- `grep -A2 vdd_arm /sys/kernel/debug/regulator/regulator_summary` 显示 900mV。
- 计时循环在低处给出两个速度，在高处给出一个。
- 你的应用最不能丢的东西，这里是帧，在两种调速器下各数一遍。

以上这里都做过。没做的：超过几分钟的长时间运行；循环以外的满载任务；测功耗而不只是温度；带有同样节点的另外四块板子；只用修复里稳压器那一半、不用频率表那一半。也没有查的：振荡器的计数器为什么在 1281 到 1300 之间变动，以及 `rockchip_rv1106_pvtpll_calibrate` 里的校准，它要找一个名叫 `cpu_pvtpll` 的时钟，而这个时钟在 `rv1106.dtsi` 里的节点是关闭的。
