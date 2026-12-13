package cli

import (
	"bytes"
	"context"
	"strings"
	"testing"

	"pmt/core"
	"pmt/model"
)

// runCLI runs pmt with suites and args and returns its exit code and what it printed.
func runCLI(suites []core.Suite, args ...string) (code int, stdout, stderr string) {
	var out, errOut bytes.Buffer
	code = Run(args, suites, &out, &errOut)
	return code, out.String(), errOut.String()
}

// suiteReturning returns a suite with one job that gives back records and err.
func suiteReturning(name string, err error, records ...model.Record) core.Suite {
	return core.Suite{
		Name: name,
		Jobs: func(context.Context, core.Options) ([]core.Job, error) {
			return []core.Job{{
				Name: name,
				Run: func(context.Context) ([]model.Record, error) {
					return records, err
				},
			}}, nil
		},
	}
}

func TestUsage(t *testing.T) {
	_, _, stderr := runCLI(nil)
	for _, entry := range commands {
		if !strings.Contains(stderr, "\n  "+entry.name+" ") {
			t.Errorf("usage does not show the %s command:\n%s", entry.name, stderr)
		}
	}
}
