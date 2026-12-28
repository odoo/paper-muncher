package core

import (
	"context"
	"errors"
	"fmt"
	"runtime"
	"slices"
	"strings"
	"sync"
	"sync/atomic"
	"testing"
	"time"

	"pmt/model"
)

// fakeReporter keeps everything the runner gives it, so tests can check it.
type fakeReporter struct {
	started   bool
	suites    []string // the suites that started
	records   []model.Record
	done      []SuiteSummary
	finished  bool
	finishErr error
}

func (f *fakeReporter) Start(model.RunInfo) { f.started = true }

func (f *fakeReporter) SuiteStart(name string) { f.suites = append(f.suites, name) }

func (f *fakeReporter) Add(record model.Record) {
	f.records = append(f.records, record)
}

func (f *fakeReporter) SuiteDone(summary SuiteSummary) {
	f.done = append(f.done, summary)
}

func (f *fakeReporter) Finish([]SuiteSummary) error {
	f.finished = true

	return f.finishErr
}

func job(name string, records ...model.Record) Job {
	return Job{
		Name: name,
		Run: func(context.Context) ([]model.Record, error) {
			return records, nil
		},
	}
}

func pass(id string) model.Record {
	return model.Record{
		ID:       id,
		Actual:   model.Pass,
		Expected: model.Pass,
	}
}

func suite(name string, jobs ...Job) Suite {
	return Suite{
		Name: name,
		Jobs: func(context.Context, Options) ([]Job, error) {
			return jobs, nil
		},
	}
}

// runSuites runs suites with a fake reporter and returns the summaries and the reporter.
func runSuites(t *testing.T, suites ...Suite) ([]SuiteSummary, *fakeReporter) {
	t.Helper()
	reporter := &fakeReporter{}
	runner := &Runner{Reporters: []Reporter{reporter}}
	summaries, err := runner.Run(context.Background(), model.RunInfo{}, suites)
	if err != nil {
		t.Fatal(err)
	}
	return summaries, reporter
}

func TestAllPass(t *testing.T) {
	summaries, reporter := runSuites(t,
		suite("reftest", job("a", pass("a")), job("b", pass("b"))),
		suite("html5lib", job("c", pass("c"))),
	)

	if !reporter.started {
		t.Error("Start was not called")
	}
	if got := len(reporter.records); got != 3 {
		t.Errorf("records = %d, want 3", got)
	}

	if got := summaries[0].Counts[model.Pass]; got != 2 {
		t.Errorf("reftest pass = %d, want 2", got)
	}
	if got := summaries[1].Counts[model.Pass]; got != 1 {
		t.Errorf("html5lib pass = %d, want 1", got)
	}

	for _, summary := range summaries {
		if len(summary.Errs) != 0 || len(summary.Mismatches) != 0 {
			t.Errorf("%s: errs = %v, mismatches = %v, want none", summary.Name, summary.Errs, summary.Mismatches)
		}
		if summary.Duration <= 0 {
			t.Errorf("%s: duration = %v, want the time the suite took", summary.Name, summary.Duration)
		}
	}

	for _, record := range reporter.records {
		if record.Suite == "" {
			t.Errorf("%s: Suite is empty", record.ID)
		}
	}

	var done []string
	for _, summary := range reporter.done {
		done = append(done, summary.Name)
	}
	slices.Sort(done) // suites end in any order
	if want := []string{"html5lib", "reftest"}; !slices.Equal(done, want) {
		t.Errorf("SuiteDone got %v, want each of %v once", done, want)
	}
	slices.Sort(reporter.suites)
	if want := []string{"html5lib", "reftest"}; !slices.Equal(reporter.suites, want) {
		t.Errorf("SuiteStart got %v, want each of %v once", reporter.suites, want)
	}
	if !reporter.finished {
		t.Error("Finish was not called")
	}
}

func TestStrict(t *testing.T) {
	known := model.Record{ID: "known", Actual: model.Fail, Expected: model.Fail}
	counted := model.Record{ID: "counted", Actual: model.Fail}
	skipped := model.Record{ID: "skipped", Actual: model.Skip}
	runner := &Runner{Strict: true}
	summaries, err := runner.Run(context.Background(), model.RunInfo{}, []Suite{suite("reftest", job("a", pass("a"), known, counted, skipped))})
	if err != nil {
		t.Fatal(err)
	}

	var got []string
	for _, record := range summaries[0].Mismatches {
		got = append(got, record.ID)
	}
	if want := []string{"known", "counted"}; !slices.Equal(got, want) {
		t.Errorf("mismatches = %v, want %v", got, want)
	}
}

func TestJobsErrorGoesToSuite(t *testing.T) {
	errNoCheckout := errors.New("no checkout")
	broken := Suite{
		Name: "wpt",
		Jobs: func(context.Context, Options) ([]Job, error) {
			return nil, errNoCheckout
		},
	}
	summaries, _ := runSuites(t, suite("reftest", job("a", pass("a"))), broken)

	if working := summaries[0]; len(working.Errs) != 0 || working.Counts[model.Pass] != 1 {
		t.Errorf("reftest: errs = %v, counts = %v, want no error and 1 pass", working.Errs, working.Counts)
	}
	if errs := summaries[1].Errs; len(errs) != 1 || !errors.Is(errs[0], errNoCheckout) {
		t.Errorf("wpt: errs = %v, want only %q", errs, errNoCheckout)
	}
}

func TestJobErrorGoesToSuite(t *testing.T) {
	errHalfDone := errors.New("half done")
	half := Job{
		Name: "half",
		Run: func(context.Context) ([]model.Record, error) {
			return []model.Record{pass("a")}, errHalfDone
		},
	}
	summaries, _ := runSuites(t, suite("reftest", half))

	summary := summaries[0]
	if got := summary.Counts[model.Pass]; got != 1 {
		t.Errorf("pass = %d, want 1: the records of a job that also failed are kept", got)
	}
	if len(summary.Errs) != 1 {
		t.Fatalf("errs = %v, want 1 error", summary.Errs)
	}
	if err := summary.Errs[0]; !errors.Is(err, errHalfDone) || !strings.HasPrefix(err.Error(), "half: ") {
		t.Errorf("err = %q, want %q wrapped and named after the job", err, errHalfDone)
	}
}

func TestJobPanicIsError(t *testing.T) {
	crash := Job{
		Name: "crash",
		Run: func(context.Context) ([]model.Record, error) {
			panic("boom")
		},
	}
	summaries, _ := runSuites(t, suite("reftest", crash, job("a", pass("a"))))

	summary := summaries[0]
	if len(summary.Errs) != 1 || !strings.HasPrefix(summary.Errs[0].Error(), "crash: panic: boom") {
		t.Errorf("errs = %v, want one error starting with %q", summary.Errs, "crash: panic: boom")
	}
	if got := summary.Counts[model.Pass]; got != 1 {
		t.Errorf("pass = %d, want 1: the other job still runs", got)
	}
}

func TestJobsPanicIsError(t *testing.T) {
	broken := Suite{
		Name: "wpt",
		Jobs: func(context.Context, Options) ([]Job, error) { panic("boom") },
	}
	summaries, _ := runSuites(t, broken)
	if errs := summaries[0].Errs; len(errs) != 1 || !strings.HasPrefix(errs[0].Error(), "panic: boom") {
		t.Errorf("errs = %v, want one error starting with %q", errs, "panic: boom")
	}
}

func TestNoTestsIsError(t *testing.T) {
	summaries, _ := runSuites(t, suite("no jobs"), suite("no records", job("a")))
	for _, summary := range summaries {
		if len(summary.Errs) != 1 {
			t.Errorf("%s: errs = %v, want 1 error", summary.Name, summary.Errs)
		}
	}
}

func TestNumWorkers(t *testing.T) {
	for _, test := range []struct {
		name    string
		workers int
		want    int
	}{
		{"set", 4, 4},
		{"default is the number of CPUs", 0, min(20, runtime.NumCPU())},
	} {
		t.Run(test.name, func(t *testing.T) {
			if most := mostAtOnce(t, test.workers); most != test.want {
				t.Errorf("at most %d jobs ran at the same time, want %d", most, test.want)
			}
		})
	}
}

// mostAtOnce runs 20 slow jobs in two suites with the given NumWorkers and
// returns how many of them ran at the same time at most.
func mostAtOnce(t *testing.T, workers int) int {
	t.Helper()
	var lock sync.Mutex
	running, most := 0, 0

	// slow returns a job that stays busy for a moment and notes how many run with it.
	slow := func(name string) Job {
		return Job{
			Name: name,
			Run: func(context.Context) ([]model.Record, error) {
				lock.Lock()
				running++
				most = max(most, running)
				lock.Unlock()

				time.Sleep(20 * time.Millisecond)

				lock.Lock()
				running--
				lock.Unlock()
				return []model.Record{pass(name)}, nil
			},
		}
	}

	var suites []Suite
	for _, name := range []string{"reftest", "html5lib"} {
		var jobs []Job
		for i := range 10 {
			jobs = append(jobs, slow(fmt.Sprintf("%s-%d", name, i)))
		}
		suites = append(suites, suite(name, jobs...))
	}

	runner := &Runner{NumWorkers: workers}
	if _, err := runner.Run(context.Background(), model.RunInfo{}, suites); err != nil {
		t.Fatal(err)
	}
	return most
}

func TestCancelStopsAndDrops(t *testing.T) {
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()

	var started atomic.Int32
	jobs := []Job{{
		Name: "first",
		Run: func(context.Context) ([]model.Record, error) {
			cancel() // like Ctrl-C while this job runs
			return []model.Record{pass("first")}, nil
		},
	}}
	for i := range 10 {
		name := fmt.Sprintf("later-%d", i)
		jobs = append(jobs, Job{
			Name: name,
			Run: func(context.Context) ([]model.Record, error) {
				started.Add(1)
				return []model.Record{pass(name)}, nil
			},
		})
	}

	reporter := &fakeReporter{}
	runner := &Runner{NumWorkers: 1, Reporters: []Reporter{reporter}}
	summaries, err := runner.Run(ctx, model.RunInfo{}, []Suite{suite("reftest", jobs...)})

	if !errors.Is(err, context.Canceled) {
		t.Errorf("err = %v, want context.Canceled", err)
	}
	if summaries != nil {
		t.Errorf("summaries = %v, want none", summaries)
	}
	// With one slot, at most one more job can win the race against the cancel.
	if got := started.Load(); got > 1 {
		t.Errorf("%d jobs started after the cancel, want at most 1", got)
	}
	if len(reporter.records) != 0 || len(reporter.done) != 0 || reporter.finished {
		t.Errorf("reporter got records %v, done %d, finished %v, want nothing", reporter.records, len(reporter.done), reporter.finished)
	}
}

func TestReporterErrorIsReturned(t *testing.T) {
	errDiskFull := errors.New("disk full")
	broken := &fakeReporter{finishErr: errDiskFull}
	working := &fakeReporter{}
	runner := &Runner{Reporters: []Reporter{broken, working}}
	_, err := runner.Run(context.Background(), model.RunInfo{}, []Suite{suite("reftest", job("a", pass("a")))})

	if !errors.Is(err, errDiskFull) {
		t.Errorf("err = %v, want %q", err, errDiskFull)
	}
	if !working.finished {
		t.Error("a failing reporter stopped the next one from finishing")
	}
}
