// Package wpt runs the web-platform-tests reftests with wptrunner.
package wpt

import (
	"context"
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
	log, err := os.CreateTemp("", "pmt-wpt-*.json")
	if err != nil {
		return nil, err
	}
	log.Close()
	defer os.Remove(log.Name())

	args := []string{
		"run", "--no-manifest-update", "--no-fail-on-unexpected",
		"--no-restart-on-unexpected",
		"--test-type", "reftest",
		"--processes", strconv.Itoa(processes),
		"--binary", *core.PaperMuncher,
		"--log-raw", log.Name(), "--reftest-screenshot", "always",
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

	records, err := readLog(log.Name())
	if err != nil {
		return nil, err
	}
	return expectGolden(records)
}

// expectGolden expects the golden tests to pass. Only they can fail the run,
// the others just count in the pass rate.
func expectGolden(records []model.Record) ([]model.Record, error) {
	goldenTests, err := os.ReadFile(*golden)
	if err != nil {
		return nil, err
	}
	mustPass := strings.Fields(string(goldenTests))

	for index, record := range records {
		if slices.Contains(mustPass, record.ID) {
			records[index].Expected = model.Pass
		}
	}
	return records, nil
}
