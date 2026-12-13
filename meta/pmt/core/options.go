package core

import "time"

// Options are what a suite gets from the command line.
type Options struct {
	Timeout time.Duration // the time limit of one test
}
