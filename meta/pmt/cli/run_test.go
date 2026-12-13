package cli

import (
	"context"
	"errors"
	"flag"
	"os"
	"slices"
	"strings"
	"testing"
	"time"

	"pmt/core"
	"pmt/model"
)

func TestRunExitCodes(t *testing.T) {
	suites := []core.Suite{
		suiteReturning("ok", nil, model.Record{ID: "a", Actual: model.Pass, Expected: model.Pass}),
		suiteReturning("bad", nil, model.Record{ID: "b", Actual: model.Fail, Expected: model.Pass}),
		suiteReturning("broken", errors.New("renderer missing")),
	}
	for _, test := range []struct {
		name string
		args []string
		want int
	}{
		{"all pass", []string{"run", "ok"}, 0},
		{"mismatch", []string{"run", "ok", "bad"}, 1},
		{"job error", []string{"run", "broken"}, 2},
		{"error beats mismatch", []string{"run", "broken", "bad"}, 2},
		{"unknown suite", []string{"run", "nope"}, 2},
		{"no suite", []string{"run"}, 2},
		{"bad flag", []string{"run", "-j", "x", "ok"}, 2},
		{"help", []string{"run", "-h"}, 0},
		{"unknown command", []string{"lsit"}, 2},
		{"no command", nil, 2},
	} {
		t.Run(test.name, func(t *testing.T) {
			if code, _, stderr := runCLI(suites, test.args...); code != test.want {
				t.Errorf("exit code = %d, want %d\nstderr: %s", code, test.want, stderr)
			}
		})
	}
}

func TestInterrupt(t *testing.T) {
	// The job sends Ctrl-C to pmt itself, then waits until the runner stops it.
	slow := core.Suite{
		Name: "slow",
		Jobs: func(context.Context, core.Options) ([]core.Job, error) {
			return []core.Job{{
				Name: "wait",
				Run: func(ctx context.Context) ([]model.Record, error) {
					self, _ := os.FindProcess(os.Getpid())
					self.Signal(os.Interrupt)
					select {
					case <-ctx.Done():
						return nil, nil
					case <-time.After(5 * time.Second):
						return nil, errors.New("Ctrl-C did not stop the run")
					}
				},
			}}, nil
		},
	}

	code, _, stderr := runCLI([]core.Suite{slow}, "run", "slow")
	if code != 130 || !strings.Contains(stderr, "interrupted") {
		t.Errorf("exit code = %d, stderr = %q, want 130 and \"interrupted\"", code, stderr)
	}
}

// probe returns a suite that notes the options it was given.
func probe(seen *core.Options) core.Suite {
	return core.Suite{
		Name: "probe",
		Jobs: func(_ context.Context, options core.Options) ([]core.Job, error) {
			*seen = options
			return nil, nil
		},
	}
}

func TestTimeoutFlag(t *testing.T) {
	for _, test := range []struct {
		name string
		args []string
		want time.Duration
	}{
		{"default", nil, 10 * time.Second},
		{"flag", []string{"-timeout", "5s"}, 5 * time.Second},
	} {
		t.Run(test.name, func(t *testing.T) {
			var seen core.Options

			args := slices.Concat([]string{"run"}, test.args, []string{"probe"})
			if code, _, stderr := runCLI([]core.Suite{probe(&seen)}, args...); code != 0 {
				t.Fatalf("exit code = %d, want 0\nstderr: %s", code, stderr)
			}
			if seen.Timeout != test.want {
				t.Errorf("timeout = %v, want %v", seen.Timeout, test.want)
			}
		})
	}
}

func TestSuiteFlags(t *testing.T) {
	flags := flag.NewFlagSet("probe", flag.ContinueOnError)
	mode := flags.String("probe-mode", "fast", "how the probe runs")
	suite := suiteReturning("probe", nil)
	suite.Flags = flags

	if code, _, stderr := runCLI([]core.Suite{suite}, "run", "--probe-mode", "slow", "probe"); code != 0 {
		t.Fatalf("exit code = %d, want 0\nstderr: %s", code, stderr)
	}
	if *mode != "slow" {
		t.Errorf("probe-mode = %q, want %q", *mode, "slow")
	}

	_, _, stderr := runCLI([]core.Suite{suite}, "run", "-h")
	if !strings.Contains(stderr, "\nprobe flags:\n  -probe-mode") {
		t.Errorf("run -h does not show the probe flags under their suite:\n%s", stderr)
	}
}

func TestExitCodeReporterError(t *testing.T) {
	var stderr strings.Builder
	if code := exitCode(nil, errors.New("disk full"), &stderr); code != 2 {
		t.Errorf("exit code = %d, want 2", code)
	}
	if !strings.Contains(stderr.String(), "disk full") {
		t.Errorf("stderr = %q, want the reporter's error", stderr.String())
	}
}
