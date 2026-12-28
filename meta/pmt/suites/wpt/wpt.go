// Package wpt runs the web-platform-tests reftests with wptrunner.
package wpt

import (
	"context"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"slices"
	"strconv"
	"strings"

	"pmt/core"
	"pmt/model"
)

var (
	wptDir     = core.Flags.String("wpt-dir", "wpt", "the web-platform-tests checkout, with its MANIFEST.json")
	include    = core.Flags.String("wpt-include", "includelist", "the file listing the folders to run, one per line")
	golden     = core.Flags.String("wpt-golden", "golden", "the file listing the tests that must pass, one per line")
	goldenOnly = core.Flags.Bool("wpt-golden-only", false, "run only the tests of the golden file")
	path       = core.Flags.String("wpt-path", "", "run only this test, or the tests in this folder, such as /css/css-color/")
	plugin     = core.Flags.String("wpt-plugin", "plugin", "the folder of the plugin that adds paper-muncher to wptrunner")
)

// Suite runs the web-platform-tests reftests.
var Suite = core.Suite{
	Name: "wpt",
	Help: "web-platform-tests reftests, run with wptrunner",
	Jobs: jobs,
}

// One job: wptrunner runs the tests in parallel itself.
func jobs(_ context.Context, options core.Options) ([]core.Job, error) {
	return []core.Job{{
		Name: "wptrunner",
		Run: func(ctx context.Context) ([]model.Record, error) {
			return run(ctx, options.NumWorkers)
		},
	}}, nil
}

func run(ctx context.Context, processes int) ([]model.Record, error) {
	report, err := os.CreateTemp("", "pmt-wpt-*.json")
	if err != nil {
		return nil, err
	}
	report.Close()
	defer os.Remove(report.Name())

	args := []string{
		"run", "--no-manifest-update", "--no-fail-on-unexpected",
		"--no-restart-on-unexpected",
		"--test-type", "reftest",
		"--processes", strconv.Itoa(processes),
		"--binary", *core.PaperMuncher,
		"--log-wptreport", report.Name(),
	}
	if *path != "" {
		args = append(args, "paper_muncher", *path)
	} else if *goldenOnly {
		args = append(args, "--include-file", *golden, "paper_muncher")
	} else {
		args = append(args, "--include-file", *include, "paper_muncher")
	}
	outcome, err := core.Exec(ctx, core.Cmd{
		Name: filepath.Join(*wptDir, "wpt"),
		Args: args,
		Env:  []string{"PYTHONPATH=" + *plugin},
	})
	if err != nil {
		return nil, err
	}
	if outcome.Failure != model.Unset {
		output := append(outcome.Stdout, outcome.Stderr...)
		return nil, fmt.Errorf("failed:\n%s", output[max(0, len(output)-2000):])
	}

	return readReport(report.Name())
}

func pmtStatus(wptStatus string) model.Status {
	switch wptStatus {
	case "PASS":
		return model.Pass
	case "SKIP":
		return model.Skip
	case "TIMEOUT":
		return model.Timeout
	case "CRASH":
		return model.Panic
	default:
		return model.Fail
	}
}

func readReport(reportPath string) ([]model.Record, error) {
	goldenTests, err := os.ReadFile(*golden)
	if err != nil {
		return nil, err
	}
	mustPass := strings.Fields(string(goldenTests))

	data, err := os.ReadFile(reportPath)
	if err != nil {
		return nil, err
	}
	var report struct {
		Results []struct{ Test, Status, Message string }
	}
	if err := json.Unmarshal(data, &report); err != nil {
		return nil, fmt.Errorf("wptrunner's report: %w", err)
	}

	var records []model.Record
	for _, result := range report.Results {
		record := model.Record{ID: result.Test, Actual: pmtStatus(result.Status), Message: result.Message}
		// Only golden tests can fail the run, the others just count in the pass rate.
		if slices.Contains(mustPass, result.Test) {
			record.Expected = model.Pass
		}
		records = append(records, record)
	}
	if *path != "" {
		return records, nil // runs only a part of the golden tests
	}
	for _, test := range mustPass {
		if !slices.ContainsFunc(records, func(record model.Record) bool { return record.ID == test }) {
			return records, fmt.Errorf("golden test %s did not run", test)
		}
	}
	return records, nil
}
