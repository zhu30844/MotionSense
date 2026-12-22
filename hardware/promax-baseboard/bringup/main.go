// Bringup tests a freshly assembled Pro Max baseboard from the board itself.
//
//	GOOS=linux GOARCH=arm GOARM=7 CGO_ENABLED=0 go build -o bringup .
//	./bringup              every test that moves nothing: i2c oled vin leds buttons sd
//	./bringup servo        sweeps both servos; keep the head clear
//	./bringup i2c vin      only the tests named
//	./bringup panel        every test, shown on the OLED and the lights; see panel.go
//	./bringup logname      the file the boot script adds panel's text to: one per baseboard
//
// It needs a kernel whose device tree enables what the baseboard uses: i2c1 and i2c3 (their m1
// pins only), pwm10 and pwm11 (m1 pins only), and sdio on sdmmc1m0. A test that finds its device
// missing says which one. Nothing here writes to the SD card or to the EEPROM.
package main

import (
	"context"
	"errors"
	"flag"
	"fmt"
	"io"
	"math"
	"os"
	"os/signal"
	"path/filepath"
	"strconv"
	"strings"
	"syscall"
	"time"
)

var (
	boardBus = flag.Int("i2c-board", 3, "I2C bus of the RTC, the EEPROM and the sensor")
	headBus  = flag.Int("i2c-head", 1, "I2C bus of the OLED")
	wait     = flag.Duration("wait", 10*time.Second, "how long to wait for a button")
	logDir   = flag.String("logs", "/userdata/bringup", "directory of the files logname names")
)

// GPIO numbers are bank*32 + group*8 + pin, as on Luckfox's pinout picture.
const (
	gpioLedNet  = 48 // GPIO1_C0, header pin 12
	gpioLedRec  = 49 // GPIO1_C1, pin 14
	gpioRtcInt  = 51 // GPIO1_C3, pin 16
	gpioBtnNet  = 52 // GPIO1_C4, pin 7
	gpioBtnStop = 53 // GPIO1_C5, pin 6
	gpioCardDet = 70 // GPIO2_A6, pin 29
)

// Where the SoC has the controllers the baseboard uses; sysfs names them by address.
const (
	addrPwmPan  = "ff490020" // pwm10, pin 5
	addrPwmTilt = "ff490030" // pwm11, pin 4
	addrSdio    = "ff9a0000"
)

var (
	failed int
	detail string // a short reading the last test leaves for the screen
	strict bool   // panel mode: no supply on VIN is a failure, not a note
)

func pass(format string, a ...any) { fmt.Printf("  ok    "+format+"\n", a...) }
func note(format string, a ...any) { fmt.Printf("        "+format+"\n", a...) }
func fail(format string, a ...any) {
	failed++
	fmt.Printf("  FAIL  "+format+"\n", a...)
}

// ---- I2C ----

type i2c struct{ f *os.File }

func openI2C(bus int, addr uint8) (*i2c, error) {
	f, err := os.OpenFile(fmt.Sprintf("/dev/i2c-%d", bus), os.O_RDWR, 0)
	if err != nil {
		return nil, err
	}
	// I2C_SLAVE_FORCE: the kernel's own RTC driver may hold the address.
	if _, _, e := syscall.Syscall(syscall.SYS_IOCTL, f.Fd(), 0x0706, uintptr(addr)); e != 0 {
		f.Close()
		return nil, e
	}
	return &i2c{f}, nil
}

func (d *i2c) regs(reg uint8, n int) ([]byte, error) {
	if _, err := d.f.Write([]byte{reg}); err != nil {
		return nil, err
	}
	buf := make([]byte, n)
	nread, err := d.f.Read(buf)
	if err == nil && nread != n {
		err = io.ErrUnexpectedEOF
	}
	return buf, err
}

func bcd(b byte) int { return int(b>>4)*10 + int(b&0x0f) }

func crc8(data []byte) byte {
	crc := byte(0xff)
	for _, b := range data {
		crc ^= b
		for i := 0; i < 8; i++ {
			if crc&0x80 != 0 {
				crc = crc<<1 ^ 0x31
			} else {
				crc <<= 1
			}
		}
	}
	return crc
}

func testI2C() {
	fmt.Printf("i2c: bus %d\n", *boardBus)
	if _, err := os.Stat(fmt.Sprintf("/dev/i2c-%d", *boardBus)); err != nil {
		fail("no /dev/i2c-%d: enable i2c%d with its m1 pins in the device tree", *boardBus, *boardBus)
		return
	}
	testRTC()
	testMAC()
	testSHT()
}

func testRTC() {
	if d, err := openI2C(*boardBus, 0x68); err != nil {
		fail("DS3231 at 0x68: %v", err)
	} else {
		defer d.f.Close()
		if r, err := d.regs(0x00, 0x13); err != nil {
			fail("DS3231 at 0x68 does not answer: %v", err)
		} else {
			temp := float64(int8(r[0x11])) + float64(r[0x12]>>6)*0.25
			pass("DS3231: 20%02d-%02d-%02d %02d:%02d:%02d, %.2f C inside the chip", bcd(r[6]), bcd(r[5]&0x1f), bcd(r[4]),
				bcd(r[2]&0x3f), bcd(r[1]), bcd(r[0]), temp)
			if r[0x0f]&0x80 != 0 {
				detail = "time unset"
				note("its oscillator has stopped at some time (no coin cell yet?): the time above is not valid")
			}
		}
	}
}

func testMAC() {
	if d, err := openI2C(*boardBus, 0x50); err != nil {
		fail("24AA02E48 at 0x50: %v", err)
	} else {
		defer d.f.Close()
		if r, err := d.regs(0xfa, 6); err != nil {
			fail("24AA02E48 at 0x50 does not answer: %v", err)
		} else if blank(r) {
			fail("24AA02E48 answers but holds no address: % x", r)
		} else {
			pass("24AA02E48: address %02x:%02x:%02x:%02x:%02x:%02x", r[0], r[1], r[2], r[3], r[4], r[5])
		}
	}
}

func blank(r []byte) bool { return r[0] == 0xff && r[1] == 0xff && r[2] == 0xff }

// boardID is the baseboard's own number, the address its EEPROM was made with: 74c90f17f33d.
func boardID() (string, error) {
	d, err := openI2C(*boardBus, 0x50)
	if err != nil {
		return "", err
	}
	defer d.f.Close()
	r, err := d.regs(0xfa, 6)
	if err != nil {
		return "", err
	}
	if blank(r) {
		return "", fmt.Errorf("the EEPROM holds no address: % x", r)
	}
	return fmt.Sprintf("%x", r), nil
}

// logName gives a baseboard one file for all its runs. A board that cannot be told apart
// gets a file per run, the day and the next number not yet used that day.
func logName(dir, id string, now time.Time) string {
	if id != "" {
		return filepath.Join(dir, id+".log")
	}
	day := now.Format("20060102")
	n := 1
	taken, _ := filepath.Glob(filepath.Join(dir, day+"-*.log"))
	for _, p := range taken {
		s := strings.TrimSuffix(strings.TrimPrefix(filepath.Base(p), day+"-"), ".log")
		if k, err := strconv.Atoi(s); err == nil && k >= n {
			n = k + 1
		}
	}
	return filepath.Join(dir, fmt.Sprintf("%s-%d.log", day, n))
}

func testSHT() {
	if d, err := openI2C(*boardBus, 0x44); err != nil {
		fail("SHT40 at 0x44: %v", err)
	} else {
		defer d.f.Close()
		sht40(d)
	}
}

func sht40(d *i2c) {
	buf := make([]byte, 6)
	if _, err := d.f.Write([]byte{0xfd}); err != nil { // measure, high precision
		fail("SHT40 at 0x44 does not answer: %v", err)
		return
	}
	time.Sleep(15 * time.Millisecond)
	if n, err := d.f.Read(buf); err != nil {
		fail("SHT40 gave no reading: %v", err)
		return
	} else if n != len(buf) {
		fail("SHT40 short read: %d bytes", n)
		return
	}
	if crc8(buf[0:2]) != buf[2] || crc8(buf[3:5]) != buf[5] {
		fail("SHT40 reading fails its checksum: % x", buf)
		return
	}
	t := -45 + 175*float64(uint16(buf[0])<<8|uint16(buf[1]))/65535
	rh := -6 + 125*float64(uint16(buf[3])<<8|uint16(buf[4]))/65535
	pass("SHT40: %.1f C, %.0f %% relative humidity", t, rh)
	detail = fmt.Sprintf("%.0fC %.0f%%", t, rh)
}

// SSD1306, 128x64: on, horizontal addressing, whole screen as the window.
var ssd1306Setup = []byte{0xae, 0xd5, 0x80, 0xa8, 0x3f, 0xd3, 0x00, 0x40, 0x8d, 0x14, 0x20, 0x00, 0xa1, 0xc8, 0xda, 0x12,
	0x81, 0xcf, 0xd9, 0xf1, 0xdb, 0x40, 0xa4, 0xa6, 0x21, 0, 127, 0x22, 0, 7, 0xaf}

func testOLED() {
	fmt.Printf("oled: bus %d\n", *headBus)
	d, err := openI2C(*headBus, 0x3c)
	if err != nil {
		fail("no /dev/i2c-%d or no access: %v (enable i2c%d with its m1 pins)", *headBus, err, *headBus)
		return
	}
	defer d.f.Close()
	for _, c := range ssd1306Setup {
		if _, err := d.f.Write([]byte{0x00, c}); err != nil {
			fail("SSD1306 at 0x3c does not answer: %v", err)
			return
		}
	}
	for page := 0; page < 8; page++ {
		row := []byte{0x40}
		for x := 0; x < 128; x++ {
			if (x/16+page)%2 == 0 { // 16-pixel squares
				row = append(row, 0xff)
			} else {
				row = append(row, 0x00)
			}
		}
		if _, err := d.f.Write(row); err != nil {
			fail("SSD1306 stopped answering: %v", err)
			return
		}
	}
	pass("SSD1306 answers; it should show a chessboard of 16-pixel squares")
}

// ---- input voltage ----

func testVin() {
	fmt.Println("vin: SARADC channel 1, mean of 64 readings, VIN / 11 with the Pro Max pull-up")
	raws, _ := filepath.Glob("/sys/bus/iio/devices/iio:device*/in_voltage1_raw")
	if len(raws) == 0 {
		fail("no SARADC in /sys/bus/iio")
		return
	}
	scale, err := readNumber(filepath.Join(filepath.Dir(raws[0]), "in_voltage_scale")) // mV per count
	// One reading wanders by about 0.3 V of VIN.
	const reads = 64
	var raw float64
	for i := 0; i < reads && err == nil; i++ {
		var r float64
		r, err = readNumber(raws[0])
		raw += r / reads
	}
	if err != nil {
		fail("cannot read the SARADC: %v", err)
		return
	}
	// The Pro Max pulls SARADC_IN1 up to 1.8 V through its own 10k (R57), against R1/R2's 9.09k.
	const rpu, rth = 10.0, 100.0 * 10 / 110
	v := raw * scale / 1000
	vin := 11 * (v*(rpu+rth) - 1.8*rth) / rpu
	checkVin(vin)
}

func checkVin(vin float64) {
	detail = fmt.Sprintf("%.1fV", vin)
	switch {
	// Allow the same margin around zero as for a missing supply.
	case math.IsNaN(vin) || vin <= -1:
		fail("%.2f V at VIN: invalid reading, check the ADC and divider", vin)
	case vin < 1 && strict:
		fail("%.2f V at VIN: no 12 V supply seen; check the jack, D1/D7 and the divider R1/R2", vin)
	case vin < 1:
		note("%.2f V: nothing on the jack or the terminal (powered over Type-C?)", vin)
	case vin < 8.5 || vin > 13.5:
		fail("%.2f V at VIN: outside 9 to 12.6 V, or the divider R1/R2 is wrong", vin)
	default:
		pass("%.2f V at VIN (the supply is about 0.4 V higher, before its diode)", vin)
	}
}

func readNumber(path string) (float64, error) {
	b, err := os.ReadFile(path)
	if err != nil {
		return 0, err
	}
	return strconv.ParseFloat(strings.TrimSpace(string(b)), 64)
}

// ---- GPIO, through sysfs ----

func gpio(n int, dir string) (string, error) {
	p := fmt.Sprintf("/sys/class/gpio/gpio%d", n)
	if _, err := os.Stat(p); err != nil {
		if err := os.WriteFile("/sys/class/gpio/export", []byte(strconv.Itoa(n)), 0); err != nil {
			return "", err
		}
	}
	return p, os.WriteFile(p+"/direction", []byte(dir), 0)
}

func level(p string) (int, error) {
	v, err := readNumber(p + "/value")
	if err == nil && v != 0 && v != 1 {
		return 0, fmt.Errorf("%s: invalid GPIO level %v", p, v)
	}
	return int(v), err
}

func busy(err error) bool { return errors.Is(err, syscall.EBUSY) }

func blink(p string) error {
	for i := 0; i < 6; i++ {
		if err := writeLevel(p, (i+1)%2); err != nil {
			return err
		}
		time.Sleep(300 * time.Millisecond)
	}
	return nil
}

func testLEDs() {
	fmt.Println("leds: NET and REC blink three times each; PWR is lit whenever the board's 3.3 V is on")
	for _, l := range []struct {
		name string
		n    int
	}{{"NET (blue)", gpioLedNet}, {"REC (red)", gpioLedRec}} {
		p, err := gpio(l.n, "out")
		if err != nil {
			fail("%s on gpio %d: %v", l.name, l.n, err)
			continue
		}
		if err := blink(p); err != nil {
			fail("%s: %v", l.name, err)
		} else {
			note("%s blinked, if you saw it", l.name)
		}
	}
}

func testButtons() {
	fmt.Println("buttons: each line rests high and goes low while pressed")
	testButton("NET", gpioBtnNet)
	testButton("STOP", gpioBtnStop)
	testRtcInt()
}

func testButton(name string, n int) {
	p, err := gpio(n, "in")
	if err != nil {
		fail("%s on gpio %d: %v", name, n, err)
		return
	}
	if v, err := level(p); err != nil {
		fail("%s: %v", name, err)
		return
	} else if v == 0 {
		fail("%s already low before the press", name)
		return
	}
	fmt.Printf("        press %s within %v ...\n", name, *wait)
	if err := waitLevel(p, 0, *wait); err != nil {
		fail("%s press: %v", name, err)
	} else if err := waitLevel(p, 1, 5*time.Second); err != nil {
		fail("%s release: %v", name, err)
	} else {
		pass("%s pressed and released", name)
	}
}

func writeLevel(p string, v int) error {
	return os.WriteFile(p+"/value", []byte(strconv.Itoa(v)), 0)
}

func waitLevel(p string, want int, timeout time.Duration) error {
	end := time.Now().Add(timeout)
	for {
		v, err := level(p)
		if err != nil {
			return err
		}
		if v == want {
			return nil
		}
		if !time.Now().Before(end) {
			return fmt.Errorf("timed out waiting for level %d", want)
		}
		time.Sleep(20 * time.Millisecond)
	}
}

func testRtcInt() {
	if p, err := gpio(gpioRtcInt, "in"); err != nil {
		fail("RTC interrupt line on gpio %d: %v", gpioRtcInt, err)
	} else if v, err := level(p); err != nil {
		fail("RTC interrupt line: %v", err)
	} else if v == 1 {
		pass("RTC interrupt line rests high")
	} else {
		note("RTC interrupt line is low: an alarm flag is set in the DS3231, or R40 is missing")
	}
}

// ---- servos ----

func pwmChip(addr string) (string, error) {
	chips, _ := filepath.Glob("/sys/class/pwm/pwmchip*")
	for _, c := range chips {
		if dev, err := os.Readlink(c + "/device"); err == nil && strings.Contains(dev, addr) {
			return c, nil
		}
	}
	return "", fmt.Errorf("no PWM controller at %s: enable it with its m1 pins in the device tree", addr)
}

func testServo() {
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM, syscall.SIGHUP)
	defer stop()
	fmt.Println("servo: each goes to the middle, one end, the other end and back, then its pulses stop")
	for _, s := range []struct{ name, addr string }{{"pan", addrPwmPan}, {"tilt", addrPwmTilt}} {
		chip, err := pwmChip(s.addr)
		if err != nil {
			fail("%s: %v", s.name, err)
			continue
		}
		p := chip + "/pwm0"
		if _, err := os.Stat(p); err != nil {
			if err := os.WriteFile(chip+"/export", []byte("0"), 0); err != nil {
				fail("%s: %v", s.name, err)
				continue
			}
		}
		if err := sweep(ctx, p, 900*time.Millisecond); err != nil {
			fail("%s: %v", s.name, err)
			if ctx.Err() != nil {
				os.Exit(1)
			}
			return
		}
		note("%s swept, if you saw it move", s.name)
	}
}

func sweep(ctx context.Context, p string, delay time.Duration) (err error) {
	set := func(file, v string) error { return os.WriteFile(p+"/"+file, []byte(v), 0) }
	// A newly exported PWM can have period zero and reject even a disable.
	enabled, err := readNumber(p + "/enable")
	if err != nil {
		return err
	}
	if enabled != 0 {
		if err := set("enable", "0"); err != nil {
			return err
		}
	}
	if err := set("period", "20000000"); err != nil {
		return err
	}
	if err := set("polarity", "normal"); err != nil {
		return err
	}
	defer func() { err = errors.Join(err, set("enable", "0")) }()
	for i, us := range []int{1500, 1200, 1800, 1500} {
		if err := ctx.Err(); err != nil {
			return err
		}
		if err := set("duty_cycle", strconv.Itoa(us*1000)); err != nil {
			return err
		}
		if i == 0 {
			if err := set("enable", "1"); err != nil {
				return err
			}
		}
		select {
		case <-ctx.Done():
			return ctx.Err()
		case <-time.After(delay):
		}
	}
	return nil
}

// ---- card slot ----

func testSD() {
	fmt.Println("sd: the baseboard's card slot, on the SoC's second controller")
	if p, err := gpio(gpioCardDet, "in"); busy(err) {
		note("card-detect line is held by the kernel's driver, as it should be")
	} else if err == nil {
		if v, err := level(p); err != nil {
			fail("card detect: %v", err)
		} else {
			note("card-detect line reads %d (low means a card is in)", v)
		}
	} else {
		fail("card detect: %v", err)
	}
	hosts, _ := filepath.Glob("/sys/class/mmc_host/mmc*")
	host := ""
	for _, h := range hosts {
		if dev, err := os.Readlink(h + "/device"); err == nil && strings.Contains(dev, addrSdio) {
			host = h
		}
	}
	if host == "" {
		fail("no controller at %s: enable sdio with the sdmmc1m0 pins in the device tree", addrSdio)
		return
	}
	blocks, _ := filepath.Glob(host + "/mmc*:*/block/mmcblk*")
	if len(blocks) == 0 {
		fail("controller %s is up but sees no card", filepath.Base(host))
		return
	}
	card := filepath.Dir(filepath.Dir(blocks[0]))
	name, _ := os.ReadFile(card + "/name")
	if ios, err := os.ReadFile("/sys/kernel/debug/" + filepath.Base(host) + "/ios"); err == nil {
		for _, line := range strings.Split(string(ios), "\n") {
			if strings.HasPrefix(line, "clock") || strings.HasPrefix(line, "bus width") || strings.HasPrefix(line, "timing") {
				note("%s", line)
			}
		}
	}
	dev := "/dev/" + filepath.Base(blocks[0])
	os.WriteFile("/proc/sys/vm/drop_caches", []byte("3"), 0)
	f, err := os.Open(dev)
	if err != nil {
		fail("card %q found, but %s does not open: %v", strings.TrimSpace(string(name)), dev, err)
		return
	}
	defer f.Close()
	buf := make([]byte, 1<<20)
	start, total := time.Now(), 0
	for total < 32<<20 {
		n, err := f.Read(buf)
		total += n
		if err != nil {
			fail("read error after %d MiB: %v", total>>20, err)
			return
		}
	}
	speed := float64(total>>20) / time.Since(start).Seconds()
	pass("card %q: read %d MiB at %.1f MiB/s without an error", strings.TrimSpace(string(name)), total>>20, speed)
	detail = fmt.Sprintf("%.0fMB/s", speed)
	note("run `dmesg | grep -i mmc` as well: CRC errors there mean the lines want a lower clock")
}

func main() {
	flag.Parse()
	tests := map[string]func(){"i2c": testI2C, "oled": testOLED, "vin": testVin, "leds": testLEDs,
		"buttons": testButtons, "servo": testServo, "sd": testSD}
	names := flag.Args()
	if len(names) == 1 && names[0] == "panel" {
		panel()
		return
	}
	if len(names) == 1 && names[0] == "logname" { // for the boot script
		id, _ := boardID()
		fmt.Println(logName(*logDir, id, time.Now()))
		return
	}
	if len(names) == 1 && names[0] == "held" { // for the boot script: exit 0 while STOP is down
		if stopHeld() {
			os.Exit(0)
		}
		os.Exit(1)
	}
	if len(names) == 0 {
		names = []string{"i2c", "oled", "vin", "leds", "buttons", "sd"}
	}
	for _, n := range names {
		t, ok := tests[n]
		if !ok {
			fmt.Fprintf(os.Stderr, "no test %q; there are: i2c oled vin leds buttons servo sd\n", n)
			os.Exit(2)
		}
		t()
	}
	if failed > 0 {
		fmt.Printf("%d failed\n", failed)
		os.Exit(1)
	}
	fmt.Println("nothing failed; what only eyes can judge is listed above")
}
