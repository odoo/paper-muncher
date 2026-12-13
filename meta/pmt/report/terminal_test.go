package report

import (
	"bytes"
	"errors"
	"testing"
	"time"

	"pmt/core"
	"pmt/model"
)

func TestTerminal(t *testing.T) {
	ok := core.SuiteSummary{
		Name:     "html5lib",
		Counts:   map[model.Status]int{model.Pass: 8900, model.Fail: 12},
		Duration: 1230 * time.Millisecond,
	}
	bad := core.SuiteSummary{
		Name:   "reftest",
		Counts: map[model.Status]int{model.Pass: 1200, model.Fail: 10, model.Panic: 2},
		Mismatches: []model.Record{
			// out of order on purpose: the terminal sorts them by status
			{ID: "css/break/frag.xhtml#a71c", Actual: model.Panic, Expected: model.Pass, Message: "line 7\nmore"},
			{ID: "css/overflow/clip.xhtml#3fa9", Actual: model.Fail, Expected: model.Pass},
		},
		Errs: []error{
			errors.New("css/fonts/a.xhtml: panic: boom\ngoroutine 7 [running]:\n"),
			errors.New("css/fonts/b.xhtml: exit status 1"),
		},
		Duration: 34 * time.Second,
	}
	broken := core.SuiteSummary{
		Name:   "wpt",
		Counts: map[model.Status]int{},
		Errs:   []error{errors.New("could not start: no wpt checkout")},
	}
	unexpected := core.SuiteSummary{
		Name:       "fuzz",
		Counts:     map[model.Status]int{model.Pass: 5, model.Fail: 1},
		Mismatches: []model.Record{{ID: "seed-7", Actual: model.Fail, Expected: model.Pass}},
		Duration:   2 * time.Second,
	}

	var output bytes.Buffer
	terminal := NewTerminal(&output)
	terminal.Start(model.RunInfo{
		Commit: "3fa9c2e1d0b4ff", Branch: "main", Dirty: true,
		OS: "linux", Arch: "amd64",
	})
	terminal.SuiteDone(ok)
	terminal.SuiteDone(bad)
	terminal.SuiteDone(broken)
	terminal.SuiteDone(unexpected)
	if err := terminal.Finish([]core.SuiteSummary{ok, bad, broken, unexpected}); err != nil {
		t.Fatalf("Finish: %v", err)
	}

	want := `pmt  3fa9c2e on main (dirty)  linux/amd64

✓ html5lib   8912 · 1.2s
! reftest    1212 · 34s  (2 errors · 2 unexpected)
! wpt        0 · 0s  (1 error)
✗ fuzz       6 · 2s  (1 unexpected)

reftest
 ├─ ! css/fonts/a.xhtml: panic: boom
 │     goroutine 7 [running]:
 ├─ ! css/fonts/b.xhtml: exit status 1
 ├─ ✗ css/overflow/clip.xhtml#3fa9  FAIL    (expected PASS)
 ├─ ✗ css/break/frag.xhtml#a71c     PANIC   (expected PASS)  line 7
 └─ 1200 pass · 10 fail · 2 panic · 2 errors · 2 unexpected

wpt
 ├─ ! could not start: no wpt checkout
 └─ 1 error

fuzz
 ├─ ✗ seed-7  FAIL    (expected PASS)
 └─ 5 pass · 1 fail · 1 unexpected
`
	if got := output.String(); got != want {
		t.Errorf("output:\n%s\nwant:\n%s", got, want)
	}
}

func TestTerminalWithoutGit(t *testing.T) {
	var output bytes.Buffer
	NewTerminal(&output).Start(model.RunInfo{OS: "linux", Arch: "amd64"})
	if got, want := output.String(), "pmt  linux/amd64\n\n"; got != want {
		t.Errorf("header = %q, want %q", got, want)
	}
}
