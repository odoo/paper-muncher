package core

import (
	"time"

	"pmt/model"
)

// SuiteSummary is how a suite ended.
type SuiteSummary struct {
	Name       string
	Counts     map[model.Status]int
	Mismatches []model.Record
	Errs       []error
	Duration   time.Duration
}

// Reporter shows or stores the results of a run.
//
// The runner calls Start once, SuiteStart when a suite's first job starts, Add
// for each record, SuiteDone after a suite's last record, and Finish at the
// end. It never calls them at the same time. Finish returns the reporter's own
// error.
type Reporter interface {
	Start(info model.RunInfo)
	SuiteStart(name string)
	Add(r model.Record)
	SuiteDone(s SuiteSummary)
	Finish(suites []SuiteSummary) error
}
