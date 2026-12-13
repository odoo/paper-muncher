package report

import (
	"cmp"
	"fmt"
	"io"
	"slices"
	"strings"
	"time"

	"pmt/core"
	"pmt/model"
)

// Terminal prints a run as plain text.
type Terminal struct {
	out io.Writer
}

var _ core.Reporter = (*Terminal)(nil)

// NewTerminal returns a Terminal that writes to out.
func NewTerminal(out io.Writer) *Terminal {
	return &Terminal{out: out}
}

// Start prints a header saying where the run happens.
func (t *Terminal) Start(info model.RunInfo) {
	commit := info.Commit
	if len(commit) > 7 {
		commit = commit[:7]
	}

	dirty := ""
	if info.Dirty {
		dirty = " (dirty)"
	}

	where := "" // empty outside a git checkout
	if commit != "" {
		where = fmt.Sprintf("%s on %s%s  ", commit, info.Branch, dirty)
	}
	fmt.Fprintf(t.out, "pmt  %s%s/%s\n\n", where, info.OS, info.Arch)
}

// Add does nothing: plain mode prints only whole suites.
func (t *Terminal) Add(model.Record) {}

// SuiteDone prints one line for the suite: its count, time and problems.
func (t *Terminal) SuiteDone(summary core.SuiteSummary) {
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
	took := summary.Duration.Round(100 * time.Millisecond)
	fmt.Fprintf(t.out, "%s %-10s %d · %v", symbol, summary.Name, total, took)
	if found := problems(summary); found != "" {
		fmt.Fprintf(t.out, "  (%s)", found)
	}
	fmt.Fprintln(t.out)
}

// Finish prints the errors and mismatches of every suite that had some.
func (t *Terminal) Finish(suites []core.SuiteSummary) error {
	for _, summary := range suites {
		if len(summary.Errs) == 0 && len(summary.Mismatches) == 0 {
			continue
		}
		// A skipped test, or one with no expectation, never does.
		fmt.Fprintf(t.out, "\n%s\n", summary.Name)
		t.errors(summary.Errs)
		t.mismatches(summary.Mismatches)

		last := problems(summary)
		if counted := counts(summary.Counts); counted != "" {
			last = counted + " · " + last
		}
		fmt.Fprintf(t.out, " └─ %s\n", last)
	}
	return nil
}

// errors prints every error in full. Lines after the first are indented
// under it, so a panic's stack stays readable.
func (t *Terminal) errors(errs []error) {
	for _, err := range errs {
		lines := strings.Split(strings.TrimRight(err.Error(), "\n"), "\n")
		fmt.Fprintf(t.out, " ├─ ! %s\n", lines[0])
		for _, line := range lines[1:] {
			fmt.Fprintf(t.out, " │     %s\n", line)
		}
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
