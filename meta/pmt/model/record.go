// Package model holds the data every part of pmt shares.
package model

import (
	"fmt"
	"time"
)

// Status is how a test ended.
type Status int

const (
	Unset Status = iota
	Pass
	Fail
	Skip
	Timeout
	Panic
)

// String returns the status in capitals, as reports show it.
func (s Status) String() string {
	switch s {
	case Unset:
		return "UNSET"
	case Pass:
		return "PASS"
	case Fail:
		return "FAIL"
	case Skip:
		return "SKIP"
	case Timeout:
		return "TIMEOUT"
	case Panic:
		return "PANIC"
	default:
		return fmt.Sprintf("UNKNOWN STATUS(%d)", int(s))
	}
}

// Record is what happened to one test.
type Record struct {
	Suite, ID        string
	Actual, Expected Status
	Message          string
	Details          []Detail
}

// Detail is something a report can show about a test, such as the image it
// made: a text, an image or a page.
type Detail struct {
	Label string
	Text  string
	Image []byte
	Page  *Page
}

// Page is a page the browser can render. It has a File or a Source.
type Page struct {
	File          string // its path
	Source        string // its XHTML
	Width, Height string // in CSS units, such as "800px"
}

// Mismatch reports whether r should fail the run.
func (r Record) Mismatch() bool {
	if r.Actual == Skip || r.Expected == Unset {
		return false
	}

	return r.Actual != r.Expected
}

// RunInfo says where and when a run happened.
type RunInfo struct {
	Commit    string
	Branch    string
	Dirty     bool
	OS        string
	Arch      string
	StartedAt time.Time
}
