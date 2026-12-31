// Package html5lib holds what the html5lib tokenizer and tree suites share.
package html5lib

import (
	"bytes"
	"context"
	"encoding/json"
	"os"
	"path/filepath"
	"reflect"
	"slices"
	"strconv"
	"time"

	"pmt/core"
	"pmt/model"
)

var (
	binary   = core.Flags.String("html5lib-binary", "html5lib-tests-runner", "the program that runs the tests")
	testsDir = core.Flags.String("html5lib-dir", "html5lib-tests", "the html5lib-tests checkout")
	xfailDir = core.Flags.String("html5lib-xfail", "xfail", "the folder of the xfail files, which list the tests known to fail")
	update   = core.Flags.Bool("html5lib-update", false, "write the tests that fail in this run to the xfail files")
)

// groupSize is how many tests one runner process runs.
const groupSize = 100

// Jobs gives one job per group of tests in the files matching pattern.
func Jobs(runner, pattern string, split func(data []byte) ([][]byte, error), options core.Options) ([]core.Job, error) {
	tests, err := readTests(pattern, split)
	if err != nil {
		return nil, err
	}
	xfailPath := filepath.Join(*xfailDir, runner+"-xfail.txt")
	xfail, err := readXfail(xfailPath)
	if err != nil {
		return nil, err
	}

	for index := range tests {
		test := &tests[index]
		test.expected = model.Pass
		if slices.Contains(xfail, test.id) {
			test.expected = model.Fail
		}
	}

	if *update {
		return []core.Job{{
			Name: "update",
			Run: func(ctx context.Context) ([]model.Record, error) {
				return updateXfail(ctx, runner, tests, options.Timeout, xfailPath)
			},
		}}, nil
	}

	var result []core.Job
	for group := range slices.Chunk(tests, groupSize) {
		result = append(result, core.Job{
			Name: group[0].id,
			Run: func(ctx context.Context) ([]model.Record, error) {
				return runGroup(ctx, runner, group, options.Timeout)
			},
		})
	}
	return result, nil
}

// updateXfail runs every test and writes the xfail file.
// The records keep the old expected status, so the run shows what changed.
func updateXfail(ctx context.Context, runner string, tests []test, timeout time.Duration, path string) ([]model.Record, error) {
	var records []model.Record
	for group := range slices.Chunk(tests, groupSize) {
		groupRecords, err := runGroup(ctx, runner, group, timeout)
		if err != nil {
			return nil, err
		}
		records = append(records, groupRecords...)
	}
	if ctx.Err() != nil {
		return nil, ctx.Err()
	}
	return records, writeXfail(path, records)
}

// runGroup runs a group of tests in one runner process. If that fails, it
// runs each test as its own group, to find the one to blame.
func runGroup(ctx context.Context, runner string, tests []test, timeout time.Duration) ([]model.Record, error) {
	dir, err := os.MkdirTemp("", "pmt-html5lib-*")
	if err != nil {
		return nil, err
	}
	defer os.RemoveAll(dir)

	args := []string{"-s", runner}
	for index, test := range tests {
		input := filepath.Join(dir, strconv.Itoa(index))
		err := os.WriteFile(input, test.input, 0o644)
		if err != nil {
			return nil, err
		}
		args = append(args, input)
	}

	// The group gets one test's time limit, as it needs far less.
	outcome, err := core.Exec(ctx, core.Cmd{
		Name:    *binary,
		Args:    args,
		Timeout: timeout,
	})
	if err != nil {
		return nil, err
	}

	// The runner prints one report per line, one line per test.
	lines := bytes.Split(bytes.TrimSuffix(outcome.Stdout, []byte("\n")), []byte("\n"))
	failed := outcome.Failure != model.Unset || len(lines) != len(tests)

	var records []model.Record
	if failed && len(tests) > 1 {
		for single := range slices.Chunk(tests, 1) {
			record, err := runGroup(ctx, runner, single, timeout)
			if err != nil {
				return nil, err
			}
			records = append(records, record...)
		}
		return records, nil
	}

	for index, test := range tests {
		actual, message := outcome.Failure, outcome.Message
		if actual == model.Unset {
			actual, message = compare(lines[index])
		}
		records = append(records, model.Record{
			ID: test.id, Actual: actual, Expected: test.expected, Message: message,
			Details: details(test, outcome, lines[index]),
		})
	}
	return records, nil
}

// report is what the runner prints: the output the test expects, and each
// output it got.
type report struct {
	Reference any   `json:"reference"`
	Actual    []any `json:"actual"`
}

// compare says how a test did by the report the runner printed for it, and
// why when it failed.
func compare(line []byte) (model.Status, string) {
	var result report
	err := json.Unmarshal(line, &result)
	if err != nil {
		return model.Panic, "unreadable report: " + err.Error()
	}
	if len(result.Actual) == 0 {
		return model.Fail, "no output"
	}
	for _, actual := range result.Actual {
		if !reflect.DeepEqual(actual, result.Reference) {
			return model.Fail, "differs from the reference"
		}
	}

	return model.Pass, ""
}
