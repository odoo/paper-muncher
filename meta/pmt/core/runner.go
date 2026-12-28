package core

import (
	"context"
	"errors"
	"fmt"
	"runtime"
	"runtime/debug"
	"sync"
	"time"

	"pmt/model"
)

// Runner runs the jobs of suites and passes their records to reporters.
type Runner struct {
	NumWorkers int           // how many jobs run at the same time, 0 means the number of CPUs
	Timeout    time.Duration // the time limit of one test
	Strict     bool          // expect every test to pass
	Reporters  []Reporter

	slots chan struct{}
	mu    sync.Mutex // guards the suite summaries and the reporters
}

// acquireSlot waits for a free slot. It returns false if ctx is cancelled first.
func (r *Runner) acquireSlot(ctx context.Context) bool {
	select {
	case r.slots <- struct{}{}:
		return true
	case <-ctx.Done():
		return false
	}
}

func (r *Runner) releaseSlot() { <-r.slots }

// panicToError turns a panic into an error. It must be deferred.
func panicToError(err *error) {
	if recovered := recover(); recovered != nil {
		*err = fmt.Errorf("panic: %v\n%s", recovered, debug.Stack())
	}
}

func listJobs(ctx context.Context, suite Suite, options Options) (jobs []Job, err error) {
	defer panicToError(&err)
	return suite.Jobs(ctx, options)
}

func runJob(ctx context.Context, job Job) (records []model.Record, err error) {
	defer panicToError(&err)
	return job.Run(ctx)
}

// add counts the records of a job and passes them to the reporters.
func (r *Runner) add(summary *SuiteSummary, job string, records []model.Record, err error) {
	r.mu.Lock()
	defer r.mu.Unlock()

	for _, record := range records {
		record.Suite = summary.Name
		if r.Strict {
			record.Expected = model.Pass
		}

		summary.Counts[record.Actual]++

		if record.Mismatch() {
			summary.Mismatches = append(summary.Mismatches, record)
		}

		for _, reporter := range r.Reporters {
			reporter.Add(record)
		}
	}

	if err != nil {
		summary.Errs = append(summary.Errs, fmt.Errorf("%s: %w", job, err))
	}
}

func (r *Runner) suiteStart(name string) {
	r.mu.Lock()
	defer r.mu.Unlock()

	for _, reporter := range r.Reporters {
		reporter.SuiteStart(name)
	}
}

func (r *Runner) suiteDone(summary SuiteSummary) {
	r.mu.Lock()
	defer r.mu.Unlock()

	for _, reporter := range r.Reporters {
		reporter.SuiteDone(summary)
	}
}

// finish tells every reporter the run is over and returns all their errors.
func (r *Runner) finish(suites []SuiteSummary) error {
	var errs []error
	for _, reporter := range r.Reporters {
		errs = append(errs, reporter.Finish(suites))
	}
	return errors.Join(errs...)
}

// runSuite runs the jobs of one suite and waits for all of them.
func (r *Runner) runSuite(ctx context.Context, suite Suite) SuiteSummary {
	start := time.Now()
	summary := SuiteSummary{
		Name:   suite.Name,
		Counts: map[model.Status]int{},
	}

	options := Options{NumWorkers: cap(r.slots), Timeout: r.Timeout}
	jobs, err := listJobs(ctx, suite, options)
	if err != nil {
		summary.Errs = append(summary.Errs, err)
	}

	var wg sync.WaitGroup
	for index, job := range jobs {
		if !r.acquireSlot(ctx) {
			break
		}
		if index == 0 {
			start = time.Now() // not counting the setup and the wait for a slot
			r.suiteStart(suite.Name)
		}

		wg.Go(func() {
			defer r.releaseSlot()
			records, err := runJob(ctx, job)

			if ctx.Err() != nil {
				return // cancelled: the records may be wrong, drop them
			}

			r.add(&summary, job.Name, records, err)
		})
	}
	wg.Wait()
	summary.Duration = time.Since(start)
	if len(summary.Errs) == 0 && len(summary.Counts) == 0 {
		summary.Errs = append(summary.Errs, errors.New("no tests to run"))
	}

	if ctx.Err() == nil {
		r.suiteDone(summary)
	}

	return summary
}

// Run runs every suite and passes the records to the reporters.
// The error is about the run itself: Ctrl-C, or reporters that failed.
func (r *Runner) Run(ctx context.Context, info model.RunInfo, suites []Suite) ([]SuiteSummary, error) {
	for _, reporter := range r.Reporters {
		reporter.Start(info)
	}

	workers := r.NumWorkers
	if workers <= 0 {
		workers = runtime.NumCPU()
	}
	r.slots = make(chan struct{}, workers)

	summaries := make([]SuiteSummary, len(suites))

	var wg sync.WaitGroup
	for i, suite := range suites {
		wg.Go(func() {
			summaries[i] = r.runSuite(ctx, suite)
		})
	}
	wg.Wait()

	if err := ctx.Err(); err != nil {
		return nil, err
	}

	return summaries, r.finish(summaries)
}
