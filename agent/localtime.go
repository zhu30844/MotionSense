package main

import (
	"encoding/binary"
	"os"
	"regexp"
	"strconv"
	"strings"
	"time"
)

// The image carries no zoneinfo database and nothing exports TZ, so Go's
// time.Local resolves to UTC: it reads the TZ variable and /etc/localtime, and
// knows nothing of /etc/TZ, which is where uClibc and busybox look. The C
// daemon does read it, so it names recording directories in local time while
// the agent reasons about them in UTC. For eight hours a day -- everywhere the
// local date is already ahead of the UTC one -- that made the current day look
// like it was in the future, and lastRecordDate dropped it.
//
// The whole POSIX string is honoured, with a rule for daylight saving if it
// has one. The offset's sign is inverted by POSIX: AWST-8 is eight hours east
// of UTC.
var posixTZ = regexp.MustCompile(`^([A-Za-z]{3,})([+-]?)(\d{1,2})(?::(\d{2}))?(?::(\d{2}))?`)

func localFromEtcTZ(path string) *time.Location {
	raw, err := os.ReadFile(path)
	if err != nil {
		return nil
	}
	tz := strings.TrimSpace(string(raw))
	m := posixTZ.FindStringSubmatch(tz)
	if m == nil {
		return nil
	}

	atoi := func(s string) int { n, _ := strconv.Atoi(s); return n }
	secs := atoi(m[3])*3600 + atoi(m[4])*60 + atoi(m[5])
	if m[2] != "-" {
		secs = -secs
	}
	if loc, err := time.LoadLocationFromTZData(m[1], tzif(m[1], secs, tz)); err == nil {
		return loc
	}
	return time.FixedZone(m[1], secs)
}

// A zone file with no transitions, one zone and the POSIX string as its
// footer: Go applies the footer's rule to every time after the last transition.
func tzif(name string, secs int, posix string) []byte {
	header := func(types, chars int) []byte {
		h := append([]byte("TZif2"), make([]byte, 15+6*4)...)
		binary.BigEndian.PutUint32(h[36:], uint32(types))
		binary.BigEndian.PutUint32(h[40:], uint32(chars))
		return h
	}
	b := header(0, 0)
	b = append(b, header(1, len(name)+1)...)
	b = binary.BigEndian.AppendUint32(b, uint32(int32(secs)))
	b = append(b, 0, 0)
	b = append(b, name...)
	b = append(b, 0)
	return append(b, "\n"+posix+"\n"...)
}

func init() {
	if loc := localFromEtcTZ("/etc/TZ"); loc != nil {
		time.Local = loc
	}
}
