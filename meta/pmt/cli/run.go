package cli

import (
	"context"
	"errors"
	"flag"
	"fmt"
	"io"
	"os"
	"os/exec"
	"os/signal"
	"runtime"
	"strings"
	"time"

	"pmt/core"
	"pmt/model"
	"pmt/report"
)

// runUsage is what "pmt run -h" prints before the flags.
const runUsage = `usage: pmt run [flags] <suite>...

A suite's own flags start with its name. All flags come before the suite
names:

  pmt run --html5lib-update html5lib
  pmt run --wpt-strict --wpt-path css/css-color,css/css-fonts html5lib wpt
`

func cmdRun(suites []core.Suite, args []string, stdout, stderr io.Writer) int {
	var options runOptions
	flags := joinFlags(runFlags(&options), suites, stderr)
	if err := flags.Parse(args); err != nil {
		if errors.Is(err, flag.ErrHelp) {
			return 0
		}
		return 2
	}

	names := flags.Args()
	if len(names) == 0 {
		fmt.Fprintln(stderr, `pick at least one suite, see "pmt list" and "pmt run -h"`)
		return 2
	}

	var picked []core.Suite
	for _, name := range names {
		suite, ok := find(suites, name)
		if !ok {
			fmt.Fprintf(stderr, "unknown suite %q, see \"pmt list\"\n", name)
			return 2
		}
		picked = append(picked, suite)
	}

	// Ctrl-C cancels ctx instead of killing pmt, so the runner can stop cleanly.
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt)
	defer stop()

	runner := &core.Runner{
		NumWorkers: options.workers,
		Timeout:    options.timeout,
		Reporters:  []core.Reporter{report.NewTerminal(stdout)},
	}
	summaries, err := runner.Run(ctx, runInfo(), picked)
	return exitCode(summaries, err, stderr)
}

// exitCode turns the end of a run into pmt's exit code:
// 130 on Ctrl-C, 2 if pmt failed, 1 if a test failed, else 0.
func exitCode(suites []core.SuiteSummary, err error, stderr io.Writer) int {
	if errors.Is(err, context.Canceled) {
		fmt.Fprintln(stderr, "interrupted")
		return 130
	}
	if err != nil {
		fmt.Fprintln(stderr, err)
		return 2
	}
	code := 0
	for _, summary := range suites {
		if len(summary.Errs) > 0 {
			return 2
		}
		if len(summary.Mismatches) > 0 {
			code = 1
		}
	}
	return code
}

// runInfo says where and when this run happens. Without git, the git fields stay empty.
func runInfo() model.RunInfo {
	return model.RunInfo{
		Commit:    git("rev-parse", "HEAD"),
		Branch:    git("rev-parse", "--abbrev-ref", "HEAD"),
		Dirty:     git("status", "--porcelain") != "",
		OS:        runtime.GOOS,
		Arch:      runtime.GOARCH,
		StartedAt: time.Now(),
	}
}

// git runs git and returns its output, or "" if git fails.
func git(args ...string) string {
	output, err := exec.Command("git", args...).Output()
	if err != nil {
		return ""
	}
	return strings.TrimSpace(string(output))
}

func find(suites []core.Suite, name string) (core.Suite, bool) {
	for _, suite := range suites {
		if suite.Name == name {
			return suite, true
		}
	}
	return core.Suite{}, false
}
