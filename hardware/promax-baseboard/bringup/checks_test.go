package main

import (
	"context"
	"errors"
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestVin(t *testing.T) {
	defer func(f int, s bool, d string) { failed, strict, detail = f, s, d }(failed, strict, detail)
	for _, tc := range []struct {
		v          float64
		panel, bad bool
	}{
		{-18, false, true}, {-18, true, true}, {0.35, false, false}, {0.35, true, true}, {12, true, false}, {19.8, false, true},
	} {
		strict, failed = tc.panel, 0
		checkVin(tc.v)
		if (failed != 0) != tc.bad {
			t.Errorf("VIN %v panel %t: failed=%d", tc.v, tc.panel, failed)
		}
	}
}

func TestButtonRead(t *testing.T) {
	p := t.TempDir()
	if err := waitLevel(p, 0, 0); !errors.Is(err, os.ErrNotExist) {
		t.Fatalf("missing input: %v", err)
	}
	for _, v := range []string{"0", "1", "invalid", "2"} {
		if err := os.WriteFile(p+"/value", []byte(v), 0600); err != nil {
			t.Fatal(err)
		}
		for _, want := range []int{0, 1} {
			err := waitLevel(p, want, 0)
			if (err == nil) != (v == string("01"[want])) {
				t.Errorf("value %q want %d: %v", v, want, err)
			}
		}
	}
}

func TestHeldStopDoesNotRepeat(t *testing.T) {
	released := false
	for i, v := range []int{0, 0, 0, 1, 1, 0, 0} {
		if restartPress(&released, v) != (i == 5) {
			t.Fatalf("unexpected restart state at sample %d", i)
		}
	}
}

func TestDisplayWriteErrors(t *testing.T) {
	defer func(f int) { failed = f }(failed)
	failed = 0
	p := t.TempDir()
	if err := os.Mkdir(p+"/value", 0700); err != nil {
		t.Fatal(err)
	}
	if err := blink(p); err == nil {
		t.Error("LED write succeeded")
	}
	led := indicator{path: p}
	led.set(1)
	led.set(0)
	if failed != 1 {
		t.Fatalf("indicator failures: %d", failed)
	}
	f, err := os.Open(p)
	if err != nil {
		t.Fatal(err)
	}
	s := screen{&i2c{f}}
	s.chessboard()
	s.show("next")
	if failed != 2 || s.d != nil {
		t.Fatalf("screen failure not latched: %d", failed)
	}
}

func fakePWM(t *testing.T) string {
	t.Helper()
	p := t.TempDir()
	for _, name := range []string{"enable", "period", "polarity", "duty_cycle"} {
		if err := os.WriteFile(filepath.Join(p, name), []byte("0"), 0600); err != nil {
			t.Fatal(err)
		}
	}
	return p
}

func TestSweep(t *testing.T) {
	for _, name := range []string{"", "enable", "period", "polarity", "duty_cycle"} {
		p := fakePWM(t)
		if name != "" {
			path := filepath.Join(p, name)
			if err := os.Remove(path); err != nil {
				t.Fatal(err)
			}
			if err := os.Mkdir(path, 0700); err != nil {
				t.Fatal(err)
			}
		}
		if err := sweep(t.Context(), p, 0); (err == nil) != (name == "") {
			t.Errorf("fault %q: %v", name, err)
		}
		if name != "enable" {
			if n, err := readNumber(p + "/enable"); err != nil || n != 0 {
				t.Fatalf("enable %v: %v", n, err)
			}
		}
	}
}

func TestCancelDuringSweep(t *testing.T) {
	p := fakePWM(t)
	ctx, cancel := context.WithCancel(t.Context())
	defer cancel()
	done := make(chan error, 1)
	go func() { done <- sweep(ctx, p, time.Minute) }()
	until := time.Now().Add(2 * time.Second)
	for {
		if n, err := readNumber(p + "/enable"); err == nil && n == 1 {
			break
		}
		if time.Now().After(until) {
			t.Fatal("PWM not enabled")
		}
		time.Sleep(time.Millisecond)
	}
	cancel()
	select {
	case err := <-done:
		if !errors.Is(err, context.Canceled) {
			t.Fatal(err)
		}
	case <-time.After(2 * time.Second):
		t.Fatal("sweep ignored cancellation")
	}
	if n, err := readNumber(p + "/enable"); err != nil || n != 0 {
		t.Fatalf("enable %v: %v", n, err)
	}
}
