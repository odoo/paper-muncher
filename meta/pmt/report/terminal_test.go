package report

import (
	"bytes"
	"errors"
	"strconv"
	"strings"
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

	want := `pmt  3fa9c2e on main (dirty)  linux/amd64

✓ html5lib           8912 · 99.9% pass · 1.23s
! reftest            1212 · 99.0% pass · 34s  (2 errors · 2 unexpected)
! wpt                0 · 0s  (1 error)
✗ fuzz               6 · 83.3% pass · 2s  (1 unexpected)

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

	// Live and in colour, the screen must end up showing what plain mode prints.
	for _, live := range []bool{false, true} {
		var output bytes.Buffer
		terminal := NewTerminal(&output)
		terminal.live, terminal.color = live, painter(live)
		terminal.Start(model.RunInfo{
			Commit: "3fa9c2e1d0b4ff", Branch: "main", Dirty: true,
			OS: "linux", Arch: "amd64", StartedAt: time.Now(),
		})
		terminal.SuiteStart("html5lib")
		terminal.SuiteStart("reftest")
		terminal.Add(model.Record{Suite: "html5lib", Actual: model.Pass, Expected: model.Pass})
		terminal.Add(model.Record{Suite: "reftest", Actual: model.Fail, Expected: model.Pass})
		terminal.SuiteDone(ok)
		terminal.SuiteDone(bad)
		terminal.SuiteDone(broken)
		terminal.SuiteDone(unexpected)
		if err := terminal.Finish([]core.SuiteSummary{ok, bad, broken, unexpected}); err != nil {
			t.Fatalf("Finish: %v", err)
		}

		if live && !strings.Contains(output.String(), "\x1b[2K") {
			t.Errorf("live output draws nothing in place:\n%q", output.String())
		}
		if colored := strings.Contains(output.String(), red); colored != live {
			t.Errorf("live %v: in colour %v", live, colored)
		}
		got, total, _ := strings.Cut(screen(output.String()), "\ntotal ")
		if _, err := time.ParseDuration(strings.TrimSpace(total)); err != nil {
			t.Errorf("live %v, total time: %v", live, err)
		}
		if got != want {
			t.Errorf("live %v, screen:\n%s\nwant:\n%s", live, got, want)
		}
	}
}

// screen plays output like a terminal would, for the codes live mode uses,
// and returns what is left on the screen.
func screen(output string) string {
	lines := []string{""}
	row := 0
	for output != "" {
		switch {
		case strings.HasPrefix(output, "\x1b[2K"):
			lines[row] = ""
			output = output[len("\x1b[2K"):]
		case strings.HasPrefix(output, "\x1b["):
			end := strings.IndexAny(output, "Am")
			if output[end] == 'A' { // cursor up, and not a colour
				up, _ := strconv.Atoi(output[2:end])
				row -= up
			}
			output = output[end+1:]
		case output[0] == '\r':
			output = output[1:]
		case output[0] == '\n':
			row++
			if row == len(lines) {
				lines = append(lines, "")
			}
			output = output[1:]
		default:
			end := strings.IndexAny(output, "\x1b\r\n")
			if end < 0 {
				end = len(output)
			}
			lines[row] += output[:end]
			output = output[end:]
		}
	}
	return strings.Join(lines, "\n")
}

func TestTerminalWithoutGit(t *testing.T) {
	var output bytes.Buffer
	NewTerminal(&output).Start(model.RunInfo{OS: "linux", Arch: "amd64"})
	if got, want := output.String(), "pmt  linux/amd64\n\n"; got != want {
		t.Errorf("header = %q, want %q", got, want)
	}
}
