package core

import "time"

// Options are what a suite gets from the command line.
type Options struct {
	NumWorkers int           // how many jobs run at the same time
	Timeout    time.Duration // the time limit of one test
}
