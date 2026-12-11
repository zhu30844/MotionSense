package main

import (
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestLocalFromEtcTZ(t *testing.T) {
	const south = "AEST-10AEDT,M10.1.0,M4.1.0/3"
	const north = "CET-1CEST,M3.5.0,M10.5.0/3"
	cases := []struct {
		tz, utc, want string
	}{
		{"AWST-8", "2026-01-15 00:00:00", "2026-01-15 08:00:00 AWST"},
		{"AWST-8", "2026-07-15 17:30:00", "2026-07-16 01:30:00 AWST"},
		{"NPT-5:45", "2026-07-15 00:00:00", "2026-07-15 05:45:00 NPT"},
		{"EST5", "2026-07-15 00:00:00", "2026-07-14 19:00:00 EST"},

		{south, "2026-01-15 13:30:00", "2026-01-16 00:30:00 AEDT"},
		{south, "2026-07-15 13:30:00", "2026-07-15 23:30:00 AEST"},
		// Ends on the first Sunday of April at 03:00 AEDT.
		{south, "2026-04-04 15:59:59", "2026-04-05 02:59:59 AEDT"},
		{south, "2026-04-04 16:00:00", "2026-04-05 02:00:00 AEST"},
		// Starts on the first Sunday of October at 02:00 AEST.
		{south, "2026-10-03 15:59:59", "2026-10-04 01:59:59 AEST"},
		{south, "2026-10-03 16:00:00", "2026-10-04 03:00:00 AEDT"},

		{north, "2026-03-29 00:59:59", "2026-03-29 01:59:59 CET"},
		{north, "2026-03-29 01:00:00", "2026-03-29 03:00:00 CEST"},
		{north, "2026-10-25 00:59:59", "2026-10-25 02:59:59 CEST"},
		{north, "2026-10-25 01:00:00", "2026-10-25 02:00:00 CET"},
		// Another year, so the rule is worked out and not looked up.
		{north, "2031-07-01 22:30:00", "2031-07-02 00:30:00 CEST"},
	}
	const layout = "2006-01-02 15:04:05"
	for _, c := range cases {
		path := filepath.Join(t.TempDir(), "TZ")
		if err := os.WriteFile(path, []byte(c.tz+"\n"), 0o644); err != nil {
			t.Fatal(err)
		}
		loc := localFromEtcTZ(path)
		if loc == nil {
			t.Errorf("%s: no location", c.tz)
			continue
		}
		at, err := time.Parse(layout, c.utc)
		if err != nil {
			t.Fatal(err)
		}
		if got := at.In(loc).Format(layout + " MST"); got != c.want {
			t.Errorf("%s at %s UTC: got %s, want %s", c.tz, c.utc, got, c.want)
		}
	}
}

func TestLocalFromEtcTZUnusable(t *testing.T) {
	dir := t.TempDir()
	if loc := localFromEtcTZ(filepath.Join(dir, "missing")); loc != nil {
		t.Errorf("missing file: got %v", loc)
	}
	path := filepath.Join(dir, "TZ")
	os.WriteFile(path, []byte("<+08>-8\n"), 0o644)
	if loc := localFromEtcTZ(path); loc != nil {
		t.Errorf("quoted name: got %v", loc)
	}
}
