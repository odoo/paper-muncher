package cli

import (
	"context"
	"errors"
	"os"
	"path/filepath"
	"strings"
	"syscall"
	"testing"
	"time"

	"pmt/core"
	"pmt/core/coretest"
	"pmt/model"
)

func TestMain(m *testing.M) {
	*noHTML = true // no test should open a browser
	os.Exit(m.Run())
}

func TestReport(t *testing.T) {
	coretest.SetFlag(t, reportDir, t.TempDir())
	page := filepath.Join(*reportDir, "index.html")
	ok := suiteReturning("ok", nil, model.Record{ID: "a", Actual: model.Pass})

	runCLI([]core.Suite{ok}, "run", "ok")
	if _, err := os.Stat(page); err == nil {
		t.Error("--no-html wrote a report")
	}

	coretest.SetFlag(t, noHTML, false)
	_, stdout, _ := runCLI([]core.Suite{ok}, "run", "ok")
	if _, err := os.Stat(page); err != nil || !strings.Contains(stdout, page) {
		t.Errorf("report: %v, stdout = %q, want a report and its path", err, stdout)
	}
}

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
		{"pmt help", []string{"-h"}, 0},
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
	for _, signal := range []os.Signal{os.Interrupt, syscall.SIGTERM, syscall.SIGHUP} {
		t.Run(signal.String(), func(t *testing.T) { testInterrupt(t, signal) })
	}
}

func testInterrupt(t *testing.T, signal os.Signal) {
	// The job sends the signal to pmt itself, then waits until the runner stops it.
	slow := core.Suite{
		Name: "slow",
		Jobs: func(context.Context, core.Options) ([]core.Job, error) {
			return []core.Job{{
				Name: "wait",
				Run: func(ctx context.Context) ([]model.Record, error) {
					self, _ := os.FindProcess(os.Getpid())
					self.Signal(signal)
					select {
					case <-ctx.Done():
						return nil, nil
					case <-time.After(5 * time.Second):
						return nil, errors.New("the signal did not stop the run")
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

func TestTimeoutFlag(t *testing.T) {
	for _, test := range []struct {
		name string
		args []string
		want time.Duration
	}{
		{"default", []string{"run", "probe"}, 10 * time.Second},
		{"flag", []string{"run", "-timeout", "5s", "probe"}, 5 * time.Second},
	} {
		t.Run(test.name, func(t *testing.T) {
			t.Cleanup(func() { *timeout = 10 * time.Second })
			var seen core.Options
			probe := core.Suite{
				Name: "probe",
				Jobs: func(ctx context.Context, options core.Options) ([]core.Job, error) {
					seen = options
					return suiteReturning("probe", nil, model.Record{ID: "a"}).Jobs(ctx, options)
				},
			}

			if code, _, stderr := runCLI([]core.Suite{probe}, test.args...); code != 0 {
				t.Fatalf("exit code = %d, want 0\nstderr: %s", code, stderr)
			}
			if seen.Timeout != test.want {
				t.Errorf("timeout = %v, want %v", seen.Timeout, test.want)
			}
		})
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
