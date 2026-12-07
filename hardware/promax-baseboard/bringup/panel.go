package main

// Panel mode runs every test with the OLED and the lights as its only output, so whoever
// assembled the board needs no computer. S98bringup starts it when STOP is held at power-on.
// The full text still goes to stdout, which the boot script adds to the baseboard's own file
// under /userdata/bringup.

import (
	"fmt"
	"os"
	"strconv"
	"syscall"
	"time"
)

type screen struct{ d *i2c }

func openScreen() *screen {
	d, err := openI2C(*headBus, 0x3c)
	if err != nil {
		return nil
	}
	for _, c := range ssd1306Setup {
		if _, err := d.f.Write([]byte{0x00, c}); err != nil {
			d.f.Close()
			return nil
		}
	}
	return &screen{d}
}

// draw sends a whole frame, a page (8 pixel rows) at a time; a nil screen ignores it.
func (s *screen) draw(fb *[8][128]byte) {
	if s == nil {
		return
	}
	for _, c := range []byte{0x21, 0, 127, 0x22, 0, 7} {
		s.d.f.Write([]byte{0x00, c})
	}
	for page := range fb {
		s.d.f.Write(append([]byte{0x40}, fb[page][:]...))
	}
}

// show writes up to eight lines of 21 characters.
func (s *screen) show(lines ...string) {
	var fb [8][128]byte
	if len(lines) > 8 {
		lines = lines[len(lines)-8:]
	}
	for row, line := range lines {
		for i, ch := range line {
			if i >= 21 {
				break
			}
			if ch < 32 || ch > 126 {
				ch = '?'
			}
			copy(fb[row][i*6:], font5x8[ch-32][:])
		}
	}
	s.draw(&fb)
}

func (s *screen) chessboard() {
	var fb [8][128]byte
	for page := range fb {
		for x := range fb[page] {
			if (x/16+page)%2 == 0 {
				fb[page][x] = 0xff
			}
		}
	}
	s.draw(&fb)
}

func setLed(n, v int) {
	if p, err := gpio(n, "out"); err == nil {
		os.WriteFile(p+"/value", []byte(strconv.Itoa(v)), 0)
	}
}

func stopDown() bool {
	p, err := gpio(gpioBtnStop, "in")
	if err != nil {
		return false
	}
	v, err := level(p)
	return err == nil && v == 0
}

// stopHeld needs NET high as well: off the baseboard both lines float low, and only its pull-ups lift them.
func stopHeld() bool {
	stop, err1 := gpio(gpioBtnStop, "in")
	net, err2 := gpio(gpioBtnNet, "in")
	if err1 != nil || err2 != nil {
		return false
	}
	for i := 0; i < 10; i++ {
		s, err1 := level(stop)
		n, err2 := level(net)
		if err1 != nil || err2 != nil || s != 0 || n != 1 {
			return false
		}
		time.Sleep(50 * time.Millisecond)
	}
	return true
}

func panel() {
	strict = true
	*wait = 60 * time.Second
	scr := openScreen()
	fmt.Println("panel: self-test on the OLED and the lights")
	if id, err := boardID(); err == nil {
		fmt.Printf("panel: baseboard %s\n", id)
	} else {
		fmt.Printf("panel: the baseboard cannot be told apart: %v\n", err)
	}
	if scr == nil {
		fail("SSD1306 at 0x3c on bus %d does not answer: check the head cable and its order", *headBus)
	}
	scr.chessboard() // every pixel either way, for a look at the screen itself
	time.Sleep(3 * time.Second)

	scr.show("SELF TEST", "", "release STOP")
	for end := time.Now().Add(30 * time.Second); stopDown() && time.Now().Before(end); {
		time.Sleep(50 * time.Millisecond)
	}

	var done []string
	step := func(label, prompt string, run func()) {
		before := failed
		detail = ""
		scr.show(append(append([]string{}, done...), label+" "+prompt)...)
		run()
		verdict := "OK"
		if failed > before {
			verdict = "FAIL"
		}
		done = append(done, fmt.Sprintf("%-6s%-5s%s", label, verdict, detail))
	}
	step("RTC", "...", testRTC)
	step("MAC", "...", testMAC)
	step("T/RH", "...", testSHT)
	step("VIN", "...", testVin)
	step("SD", "...", testSD)

	scr.show(append(append([]string{}, done...), "LED blue,red blink")...)
	testLEDs()

	keys := ""
	step("KEYS", "", func() {
		for _, b := range []struct {
			name string
			n    int
		}{{"NET", gpioBtnNet}, {"STOP", gpioBtnStop}} {
			before := failed
			scr.show(append(append([]string{}, done...), "press "+b.name+" now")...)
			testButton(b.name, b.n)
			if failed > before {
				keys += b.name + "? "
			}
		}
		testRtcInt()
		detail = keys
	})

	step("SERVO", "moving", testServo)

	header := "ALL PASS"
	if failed > 0 {
		header = fmt.Sprintf("FAIL %d", failed)
	}
	fmt.Println(header)
	scr.show(append([]string{header + "  STOP=again"}, done...)...)

	// Blue steady means everything passed; red blinking means look at the list.
	for on := 1; ; on ^= 1 {
		if failed == 0 {
			setLed(gpioLedNet, 1)
			setLed(gpioLedRec, 0)
		} else {
			setLed(gpioLedNet, 0)
			setLed(gpioLedRec, on)
		}
		for i := 0; i < 10; i++ {
			if stopDown() {
				setLed(gpioLedNet, 0)
				setLed(gpioLedRec, 0)
				exe, _ := os.Executable()
				syscall.Exec(exe, os.Args, os.Environ())
			}
			time.Sleep(50 * time.Millisecond)
		}
	}
}
