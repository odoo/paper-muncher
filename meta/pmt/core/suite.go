// Package core runs suites and defines what a suite and a reporter are.
package core

import (
	"context"
	"flag"

	"pmt/model"
)

// Flags are the flags of "pmt run". Each suite adds its own, named <suite>-<flag>.
var Flags = flag.NewFlagSet("run", flag.ContinueOnError)

// PaperMuncher is the program the suites test, for those that render pages.
var PaperMuncher = Flags.String("paper-muncher", "paper-muncher", "the paper-muncher program to test")

// Suite is a named set of tests. It only describes its work, the runner
// runs it.
//
// Jobs lists the work. It may also do the setup the suite needs first.
// It returns an error only if the suite cannot run at all.
type Suite struct {
	Name string
	Help string // one line shown by "pmt list"
	Jobs func(ctx context.Context, options Options) ([]Job, error)
}

// Job is one piece of a suite's work.
//
// Run returns the records of its tests.
// It returns an error only if the job could not run. A failing
// test is a record, not an error.
type Job struct {
	Name string
	Run  func(ctx context.Context) ([]model.Record, error)
}
