package cli

import (
	"context"
	"errors"
	"flag"
	"fmt"
	"io"
	"os"
	"os/signal"
	"runtime"
	"slices"
	"strings"
	"syscall"
	"time"

	"pmt/core"
	"pmt/model"
	"pmt/report"
	"pmt/report/html"
)

// runUsage is what "pmt run -h" prints before the flags.
const runUsage = `usage: pmt run [flags] <suite>...

A suite's own flags start with its name. All flags come before the suite
names:

  pmt run --reftest-filter flex reftest
  pmt run -j 4 --timeout 30s --reftest-isolated reftest

--timeout does not apply to wpt.

flags:
`

var (
	workers     = core.Flags.Int("j", 0, "how many jobs run at the same time, 0 means the number of CPUs")
	timeout     = core.Flags.Duration("timeout", 10*time.Second, "time limit of one test")
	strict      = core.Flags.Bool("strict", false, "every test that does not pass fails the run, also the known failures")
	noHTML      = core.Flags.Bool("no-html", false, "only print the results, no HTML report")
	reportDir   = core.Flags.String("report-dir", "pmt-report", "the folder for the HTML report, which opens in the browser when the run fails")
	messagesDir = core.Flags.String("messages-dir", "", "the folder with Karm's nice.inc and witty.inc, to end the run with one of their messages")
)

func cmdRun(suites []core.Suite, args []string, stdout, stderr io.Writer) int {
	core.Flags.SetOutput(stderr)
	core.Flags.Usage = func() {
		fmt.Fprint(stderr, runUsage)
		core.Flags.PrintDefaults()
	}
	if err := core.Flags.Parse(args); err != nil {
		if errors.Is(err, flag.ErrHelp) {
			return 0
		}
		return 2
	}

	names := core.Flags.Args()
	if len(names) == 0 {
		fmt.Fprintln(stderr, `pick at least one suite, see "pmt list" and "pmt run -h"`)
		return 2
	}

	var picked []core.Suite
	for _, name := range names {
		index := slices.IndexFunc(suites, func(suite core.Suite) bool { return suite.Name == name })
		if index < 0 {
			fmt.Fprintf(stderr, "unknown suite %q, see \"pmt list\"\n", name)
			return 2
		}
		picked = append(picked, suites[index])
	}

	// These cancel ctx instead of killing pmt, so the runner can stop cleanly.
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM, syscall.SIGHUP)
	defer stop()

	terminal := report.NewTerminal(stdout)
	reporters := []core.Reporter{terminal}
	page := html.New(*reportDir)
	if !*noHTML {
		reporters = append(reporters, page)
	}
	runner := &core.Runner{
		NumWorkers: *workers,
		Timeout:    *timeout,
		Strict:     *strict,
		Reporters:  reporters,
	}
	summaries, err := runner.Run(ctx, runInfo(ctx), picked)
	code := exitCode(summaries, err, stderr)
	if err != nil {
		return code
	}
	failed := code != 0
	if text := message(*messagesDir, failed); text != "" {
		terminal.Message(text, failed)
	}
	if !*noHTML {
		fmt.Fprintln(stdout, "report", page.Path())
		if failed {
			page.Open()
		}
	}
	return code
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
func runInfo(ctx context.Context) model.RunInfo {
	return model.RunInfo{
		Commit:    git(ctx, "rev-parse", "HEAD"),
		Branch:    git(ctx, "rev-parse", "--abbrev-ref", "HEAD"),
		Dirty:     git(ctx, "status", "--porcelain") != "",
		OS:        runtime.GOOS,
		Arch:      runtime.GOARCH,
		StartedAt: time.Now(),
	}
}

// git runs git and returns its output, or "" if git fails.
func git(ctx context.Context, args ...string) string {
	outcome, err := core.Exec(ctx, core.Cmd{Name: "git", Args: args})
	if err != nil || outcome.Failure != model.Unset {
		return ""
	}
	return strings.TrimSpace(string(outcome.Stdout))
}
