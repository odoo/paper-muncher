// Package reftest renders each test and its reference and compares the images.
package reftest

import (
	"bytes"
	"context"
	"fmt"
	"os"
	"path/filepath"
	"time"

	"pmt/core"
	"pmt/model"
)

var (
	testsDir   = core.Flags.String("reftest-dir", "tests", "the folder with the reftest files")
	filter     = core.Flags.String("reftest-filter", "", "run only the test files whose path matches this regexp, like go test -run")
	binary     = core.Flags.String("reftest-binary", "paper-muncher", "the paper-muncher program that renders the tests")
	runSkipped = core.Flags.Bool("reftest-run-skipped", false, "also run the tests marked skip")
	isolated   = core.Flags.Bool("reftest-isolated", false, "render each case in its own paper-muncher process: about 2x slower, but no case can affect another")
)

// Suite runs the reftests.
var Suite = core.Suite{
	Name: "reftest",
	Help: "renders each test and its reference and compares them",
	Jobs: jobs,
}

// jobs gives one job per test block. A broken test file stops the run.
func jobs(ctx context.Context, options core.Options) ([]core.Job, error) {
	files, err := findFiles(*testsDir, *filter)
	if err != nil {
		return nil, err
	}
	if len(files) == 0 {
		return nil, fmt.Errorf("no test files in %s match %q", *testsDir, *filter)
	}

	var result []core.Job
	for _, file := range files {
		data, err := os.ReadFile(filepath.Join(*testsDir, file))
		if err != nil {
			return nil, err
		}
		blocks, err := parse(file, data)
		if err != nil {
			return nil, err
		}
		for _, block := range blocks {
			result = append(result, core.Job{
				Name: block.id,
				Run: func(ctx context.Context) ([]model.Record, error) {
					return runBlock(ctx, block, options.Timeout)
				},
			})
		}
	}
	return result, nil
}

// runBlock renders the reference and the cases of one block and judges each
// case. Skipped cases are not rendered, nor is the reference when all are.
func runBlock(ctx context.Context, block testBlock, timeout time.Duration) ([]model.Record, error) {
	var records []model.Record
	var toRun []testCase
	for _, testCase := range block.cases {
		if marked(block, testCase, "skip") && !*runSkipped {
			records = append(records, model.Record{ID: testCase.id, Actual: model.Skip})
		} else {
			toRun = append(toRun, testCase)
		}
	}
	if len(toRun) == 0 {
		return records, nil
	}

	renderings, err := renderBlock(ctx, block, append([]testCase{block.reference}, toRun...), timeout)
	if err != nil {
		return nil, err
	}
	reference, results := renderings[0], renderings[1:]
	for index, testCase := range toRun {
		records = append(records, verdict(block, testCase, reference, results[index]))
	}
	return records, nil
}

// renderBlock renders the given cases of a block in a temporary folder:
// together, unless isolated or that fails, else one by one.
func renderBlock(ctx context.Context, block testBlock, cases []testCase, timeout time.Duration) ([]rendering, error) {
	dir, err := os.MkdirTemp("", "pmt-reftest-*")
	if err != nil {
		return nil, err
	}
	defer os.RemoveAll(dir)

	if !*isolated {
		renderings, err := renderTogether(ctx, block, cases, dir, timeout)
		if renderings != nil || err != nil {
			return renderings, err
		}
	}
	var renderings []rendering
	for _, testCase := range cases {
		result, err := render(ctx, block, testCase, dir, timeout)
		if err != nil {
			return nil, err
		}
		renderings = append(renderings, result)
	}
	return renderings, nil
}

// verdict judges a case by its rendering and its reference's.
func verdict(block testBlock, testCase testCase, reference, result rendering) model.Record {
	actual, message := compare(testCase.tag, reference, result)
	record := model.Record{ID: testCase.id, Actual: actual, Expected: model.Pass, Message: message}
	if marked(block, testCase, "xfail") {
		record.Expected = model.Fail
		if actual == model.Pass {
			record.Message = `passes now, remove xfail="true"`
		}
	}
	return record
}

// compare says how a case did against its reference, and why when it failed.
func compare(tag string, reference, result rendering) (model.Status, string) {
	same := bytes.Equal(reference.image, result.image)
	switch {
	case reference.image == nil:
		return reference.failure, "reference: " + reference.message
	case result.image == nil:
		return result.failure, result.message
	case tag == "rendering" && !same:
		return model.Fail, "differs from the reference"
	case tag == "error" && same:
		return model.Fail, "same as the reference"
	}
	return model.Pass, ""
}

// marked reports whether the block or the case sets name="true".
func marked(block testBlock, testCase testCase, name string) bool {
	return block.props[name] == "true" || testCase.props[name] == "true"
}
