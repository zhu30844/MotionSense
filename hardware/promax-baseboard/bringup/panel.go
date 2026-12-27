package main

// Panel mode runs every test with the OLED and the lights as its only output, so whoever
// assembled the board needs no computer. S98bringup starts it when STOP is held at power-on.
// The full text still goes to stdout, which the boot script adds to the baseboard's own file
// under /userdata/bringup.

import (
	"fmt"
	"os"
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

func (s *screen) draw(fb *[8][128]byte) {
	if s == nil || s.d == nil {
		return
	}
	if err := s.frame(fb); err != nil {
		fail("SSD1306 refresh: %v", err)
		s.d.f.Close()
		s.d = nil
	}
}

func (s *screen) frame(fb *[8][128]byte) error {
	for _, c := range []byte{0x21, 0, 127, 0x22, 0, 7} {
		if _, err := s.d.f.Write([]byte{0x00, c}); err != nil {
			return err
		}
	}
	for page := range fb {
		if _, err := s.d.f.Write(append([]byte{0x40}, fb[page][:]...)); err != nil {
			return err
		}
	}
	return nil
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

type indicator struct{ path string }

func newIndicator(n int) *indicator {
	p, err := gpio(n, "out")
	if err != nil {
		fail("indicator GPIO %d: %v", n, err)
		return &indicator{}
	}
	return &indicator{p}
}

func (led *indicator) set(v int) {
	if led.path == "" {
		return
	}
	if err := writeLevel(led.path, v); err != nil {
		fail("indicator: %v", err)
		led.path = ""
	}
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
	stop, err := gpio(gpioBtnStop, "in")
	if err == nil {
		err = waitLevel(stop, 1, 30*time.Second)
	}
	if err != nil {
		fail("release STOP: %v", err)
	}

	var done []string
	step := func(label, prompt string, run func()) {
		detail = ""
		scr.show(append(append([]string{}, done...), label+" "+prompt)...)
		before := failed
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

	blue, red := newIndicator(gpioLedNet), newIndicator(gpioLedRec)
	// Only a new press after release can start another sweep.
	released := false
	shown := -1
	for tick := 0; ; tick++ {
		if stop != "" {
			v, err := level(stop)
			if err != nil {
				fail("STOP: %v", err)
				stop = ""
			} else if restartPress(&released, v) {
				blue.set(0)
				red.set(0)
				exe, err := os.Executable()
				if err == nil {
					err = syscall.Exec(exe, os.Args, os.Environ())
				}
				fail("restart: %v", err)
				stop = ""
			}
		}
		if failed == 0 && shown < 0 {
			red.set(0)
			if failed == 0 {
				blue.set(1)
			}
		}
		if shown != failed {
			header := "ALL PASS"
			if failed > 0 {
				header = fmt.Sprintf("FAIL %d", failed)
			}
			shown = failed
			scr.show(append([]string{header + "  STOP=again"}, done...)...)
			if shown != failed {
				continue
			}
			fmt.Println(header)
		}
		if failed > 0 && tick%10 == 0 {
			blue.set(0)
			red.set(1 - (tick/10)%2)
		}
		time.Sleep(50 * time.Millisecond)
	}
}

func restartPress(released *bool, level int) bool {
	press := *released && level == 0
	*released = level == 1
	return press
}
