package main

import (
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestLogName(t *testing.T) {
	dir := t.TempDir()
	day := time.Date(2026, 12, 7, 20, 30, 0, 0, time.UTC)
	touch := func(name string) {
		if err := os.WriteFile(filepath.Join(dir, name), nil, 0o644); err != nil {
			t.Fatal(err)
		}
	}
	check := func(id, want string) {
		t.Helper()
		if got := logName(dir, id, day); got != filepath.Join(dir, want) {
			t.Errorf("logName(%q) = %s, want %s", id, filepath.Base(got), want)
		}
	}

	check("74c90f17f33d", "74c90f17f33d.log")
	touch("74c90f17f33d.log")
	check("74c90f17f33d", "74c90f17f33d.log") // the same board keeps its file

	check("", "20261207-1.log")
	touch("20261207-1.log")
	check("", "20261207-2.log")
	touch("20261207-4.log")
	touch("20261206-9.log")    // another day
	touch("20261207-late.log") // not a number
	check("", "20261207-5.log")
}
