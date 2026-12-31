package report

import (
	"cmp"
	"fmt"
	"io"
	"os"
	"slices"
	"strings"
	"sync"
	"time"

	"pmt/core"
	"pmt/model"
)

// Terminal prints a run as text. On a terminal, it also shows each suite's
// tests as they are counted.
type Terminal struct {
	out   io.Writer
	live  bool
	start time.Time

	// Live only.
	mu    sync.Mutex  // guards the fields below and live, which tick uses too
	lines []*progress // one per suite, in the order they started
	drawn int         // how many lines the last frame drew
}

// progress is what the live line of a suite shows.
type progress struct {
	name                      string
	start                     time.Time
	count, passed, unexpected int
	done                      string // the suite's final line, once it is done
}

var spinner = []string{"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"}

var _ core.Reporter = (*Terminal)(nil)

// NewTerminal returns a Terminal that writes to out.
// It is live when out is a terminal.
func NewTerminal(out io.Writer) *Terminal {
	return &Terminal{out: out, live: isTerminal(out)}
}

// isTerminal reports whether out is a terminal.
func isTerminal(out io.Writer) bool {
	file, ok := out.(*os.File)
	if !ok {
		return false
	}
	info, err := file.Stat()
	return err == nil && info.Mode()&os.ModeCharDevice != 0
}

// Start prints a header saying where the run happens.
func (t *Terminal) Start(info model.RunInfo) {
	fmt.Fprintf(t.out, "%s\n\n", RunLine(info))

	t.start = info.StartedAt
	if t.live {
		go t.tick()
	}
}

// RunLine says where a run happens.
func RunLine(info model.RunInfo) string {
	where := "" // empty outside a git checkout
	if info.Commit != "" {
		where = fmt.Sprintf("%.7s on %s", info.Commit, info.Branch)
		if info.Dirty {
			where += " (dirty)"
		}
		where += "  "
	}
	return fmt.Sprintf("pmt  %s%s/%s", where, info.OS, info.Arch)
}

// tick draws the live lines until the run ends, also while no test finishes.
func (t *Terminal) tick() {
	for range time.Tick(100 * time.Millisecond) {
		t.mu.Lock()
		if !t.live {
			t.mu.Unlock()
			return
		}
		t.draw()
		t.mu.Unlock()
	}
}

// SuiteStart shows the live line of the suite.
func (t *Terminal) SuiteStart(name string) {
	if !t.live {
		return
	}
	t.mu.Lock()
	defer t.mu.Unlock()
	t.line(name)
}

// Add counts a record on the live line of its suite.
func (t *Terminal) Add(record model.Record) {
	if !t.live {
		return
	}
	t.mu.Lock()
	defer t.mu.Unlock()
	line := t.line(record.Suite)
	line.count++
	if record.Actual == model.Pass {
		line.passed++
	}
	if record.Mismatch() {
		line.unexpected++
	}
}

// SuiteDone prints the final line of the suite, or live, puts it in place of
// the suite's live line.
func (t *Terminal) SuiteDone(summary core.SuiteSummary) {
	if !t.live {
		fmt.Fprintln(t.out, SuiteLine(summary))
		return
	}
	t.mu.Lock()
	defer t.mu.Unlock()
	t.line(summary.Name).done = SuiteLine(summary)
	t.draw()
}

// line returns the live line of a suite, a new one if it has none yet.
func (t *Terminal) line(name string) *progress {
	for _, line := range t.lines {
		if line.name == name {
			return line
		}
	}
	line := &progress{name: name, start: time.Now()}
	t.lines = append(t.lines, line)
	return line
}

// draw writes every live line again, over the last frame.
func (t *Terminal) draw() {
	if t.drawn > 0 {
		fmt.Fprintf(t.out, "\x1b[%dA", t.drawn) // cursor up to the first line
	}
	sign := spinner[int(time.Since(t.start)/(100*time.Millisecond))%len(spinner)]
	for _, line := range t.lines {
		text := line.done
		if text == "" {
			problems := ""
			if line.unexpected > 0 {
				problems = fmt.Sprintf("%d unexpected", line.unexpected)
			}
			text = statusLine(sign, line.name, line.count, line.passed, time.Since(line.start).Round(100*time.Millisecond), problems)
		}
		fmt.Fprintf(t.out, "\r\x1b[2K%s\n", text) // clear the line, then write it
	}
	t.drawn = len(t.lines)
}

// SuiteLine is the line a suite gets once it is done: its count, time and
// problems.
func SuiteLine(summary core.SuiteSummary) string {
	symbol := "✓"
	switch {
	case len(summary.Errs) > 0:
		symbol = "!"
	case len(summary.Mismatches) > 0:
		symbol = "✗"
	}
	total := 0
	for _, count := range summary.Counts {
		total += count
	}
	return statusLine(symbol, summary.Name, total, summary.Counts[model.Pass], summary.Duration, problems(summary))
}

// statusLine is a suite's line, live or final:
// "✓ reftest    837 · 93.5% pass · 2.813s  (2 unexpected)".
func statusLine(sign, name string, count, passed int, took time.Duration, problems string) string {
	line := fmt.Sprintf("%s %-18s %d · ", sign, name, count)
	if count > 0 {
		line += fmt.Sprintf("%.1f%% pass · ", 100*float64(passed)/float64(count))
	}
	line += took.Round(time.Millisecond).String()
	if problems != "" {
		line += "  (" + problems + ")"
	}
	return line
}

// Finish prints the errors and mismatches of every suite that had some, then
// how long the whole run took.
func (t *Terminal) Finish(suites []core.SuiteSummary) error {
	t.mu.Lock()
	defer t.mu.Unlock()
	t.live = false // stops tick
	for _, summary := range suites {
		if len(summary.Errs) == 0 && len(summary.Mismatches) == 0 {
			continue
		}
		fmt.Fprintf(t.out, "\n%s\n", summary.Name)
		t.errors(summary.Errs)
		t.mismatches(summary.Mismatches)

		last := problems(summary)
		if counted := counts(summary.Counts); counted != "" {
			last = counted + " · " + last
		}
		fmt.Fprintf(t.out, " └─ %s\n", last)
	}
	fmt.Fprintf(t.out, "\ntotal %v\n", time.Since(t.start).Round(time.Millisecond))
	return nil
}

// errors prints every error in full. Lines after the first are indented
// under it, so a panic's stack stays readable.
func (t *Terminal) errors(errs []error) {
	for _, err := range errs {
		text := strings.TrimRight(err.Error(), "\n")
		fmt.Fprintf(t.out, " ├─ ! %s\n", strings.ReplaceAll(text, "\n", "\n │     "))
	}
}

// problems writes "2 errors · 3 unexpected", leaving out what is zero.
func problems(summary core.SuiteSummary) string {
	var parts []string
	if count := len(summary.Errs); count == 1 {
		parts = append(parts, "1 error")
	} else if count > 1 {
		parts = append(parts, fmt.Sprintf("%d errors", count))
	}
	if count := len(summary.Mismatches); count > 0 {
		parts = append(parts, fmt.Sprintf("%d unexpected", count))
	}
	return strings.Join(parts, " · ")
}

// mismatches prints one line per record, grouped by actual status.
func (t *Terminal) mismatches(records []model.Record) {
	sorted := slices.Clone(records)
	slices.SortFunc(sorted, func(first, second model.Record) int {
		return cmp.Or(cmp.Compare(first.Actual, second.Actual), strings.Compare(first.ID, second.ID))
	})

	width := 0
	for _, record := range sorted {
		width = max(width, len(record.ID))
	}
	for _, record := range sorted {
		fmt.Fprintf(t.out, " ├─ ✗ %-*s  %-7v (expected %v)", width, record.ID, record.Actual, record.Expected)
		if line, _, _ := strings.Cut(record.Message, "\n"); line != "" {
			fmt.Fprintf(t.out, "  %s", line)
		}
		fmt.Fprintln(t.out)
	}
}

// counts writes "1200 pass · 10 fail", leaving out statuses that did not occur.
func counts(byStatus map[model.Status]int) string {
	var parts []string
	for _, status := range []model.Status{model.Pass, model.Fail, model.Panic, model.Timeout, model.Skip} {
		if count := byStatus[status]; count > 0 {
			parts = append(parts, fmt.Sprintf("%d %s", count, strings.ToLower(status.String())))
		}
	}
	return strings.Join(parts, " · ")
}
