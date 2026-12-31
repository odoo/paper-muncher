package html5lib

import (
	"bytes"
	"context"
	"os"
	"path/filepath"
	"reflect"
	"slices"
	"testing"
	"time"

	"pmt/core"
	"pmt/core/coretest"
	"pmt/model"
)

func TestCompare(t *testing.T) {
	for _, test := range []struct {
		name    string
		report  string
		want    model.Status
		message string
	}{
		{"same", `{"reference": [["a", {"x": 1, "y": 2}]], "actual": [[["a", {"y": 2, "x": 1}]]]}`, model.Pass, ""},
		{"differs", `{"reference": "a", "actual": ["a", "b"]}`, model.Fail, "differs from the reference"},
		{"no output", `{"reference": "a", "actual": []}`, model.Fail, "no output"},
		{"unreadable", `{`, model.Panic, "unreadable report: unexpected end of JSON input"},
	} {
		t.Run(test.name, func(t *testing.T) {
			got, message := compare([]byte(test.report))
			if got != test.want || message != test.message {
				t.Errorf("compare = %v, %q, want %v, %q", got, message, test.want, test.message)
			}
		})
	}
}

func TestDetailsShowTheFirstDifference(t *testing.T) {
	line := []byte(`{"reference": "<a>\n", "actual": ["<a>\n", [["b", "<"]]]}`)
	got := details(test{input: []byte("<b>")}, core.Outcome{}, line)
	want := []model.Detail{
		{Label: "Actual (output 2 of 2)", Text: "[\n  [\n    \"b\",\n    \"<\"\n  ]\n]\n"},
		{Label: "Reference", Text: "<a>\n"},
		{Label: "Input", Text: "<b>"},
	}
	if !reflect.DeepEqual(got, want) {
		t.Errorf("details = %v, want %v", got, want)
	}
}

// TestJobs checks the status each test is expected to have.
func TestJobs(t *testing.T) {
	dir := t.TempDir()
	write(t, filepath.Join(dir, "tests", "a.txt"), "known\nother\n")
	write(t, filepath.Join(dir, "x-xfail.txt"), testID("a.txt", []byte("known\n"))+"\n")
	fakeRunner(t, dir)
	coretest.SetFlag(t, testsDir, dir)
	coretest.SetFlag(t, xfailDir, dir)

	lines := func(data []byte) ([][]byte, error) { return slices.Collect(bytes.Lines(data)), nil }
	jobs, err := Jobs("x", "tests/*.txt", lines, core.Options{Timeout: 10 * time.Second})
	if err != nil {
		t.Fatal(err)
	}
	var records []model.Record
	for _, job := range jobs {
		jobRecords, err := job.Run(context.Background())
		if err != nil {
			t.Fatal(err)
		}
		records = append(records, jobRecords...)
	}
	if len(records) != 2 {
		t.Fatalf("%d records, want one per test: 2", len(records))
	}
	for index, want := range []model.Status{model.Fail, model.Pass} {
		if records[index].Expected != want {
			t.Errorf("%s: expected %v, want %v", records[index].ID, records[index].Expected, want)
		}
	}
}

// TestUpdate checks that an update shows what changed, and lists the tests that
// fail but not the ones that crash.
func TestUpdate(t *testing.T) {
	dir := t.TempDir()
	write(t, filepath.Join(dir, "tests", "a.txt"), "fixed\nfail\ncrash\n")
	fixed, fail := testID("a.txt", []byte("fixed\n")), testID("a.txt", []byte("fail\n"))
	path := filepath.Join(dir, "x-xfail.txt")
	write(t, path, fixed+"\n")
	fakeRunner(t, dir)
	coretest.SetFlag(t, testsDir, dir)
	coretest.SetFlag(t, xfailDir, dir)
	coretest.SetFlag(t, update, true)

	lines := func(data []byte) ([][]byte, error) { return slices.Collect(bytes.Lines(data)), nil }
	jobs, err := Jobs("x", "tests/*.txt", lines, core.Options{Timeout: 10 * time.Second})
	if err != nil {
		t.Fatal(err)
	}
	records, err := jobs[0].Run(context.Background())
	if err != nil {
		t.Fatal(err)
	}
	if len(records) != 3 || slices.ContainsFunc(records, func(record model.Record) bool { return !record.Mismatch() }) {
		t.Errorf("records = %v, want 3 that differ from the old xfail file", records)
	}

	xfail, err := readXfail(path)
	if err != nil {
		t.Fatal(err)
	}
	if want := []string{fail}; !slices.Equal(xfail, want) {
		t.Errorf("xfail file = %v, want %v", xfail, want)
	}
}

func TestWriteXfailKeepsKnownCrash(t *testing.T) {
	path := filepath.Join(t.TempDir(), "xfail.txt")
	err := writeXfail(path, []model.Record{
		{ID: "known", Actual: model.Panic, Expected: model.Fail},
		{ID: "new", Actual: model.Panic, Expected: model.Pass},
	})
	if err != nil {
		t.Fatal(err)
	}
	xfail, err := readXfail(path)
	if err != nil {
		t.Fatal(err)
	}
	if want := []string{"known"}; !slices.Equal(xfail, want) {
		t.Errorf("xfail file = %v, want %v", xfail, want)
	}
}

// TestRunGroup runs a group of tests in one runner process, and one by one
// when the runner crashes or misses a report.
func TestRunGroup(t *testing.T) {
	for _, scenario := range []struct {
		name   string
		inputs []string
		want   []model.Status
		starts int
	}{
		{"together", []string{"a", "b", "fail"}, []model.Status{model.Pass, model.Pass, model.Fail}, 1},
		{"one by one after a crash", []string{"a", "crash"}, []model.Status{model.Pass, model.Panic}, 3},
		{"one by one after a missing report", []string{"a", "silent"}, []model.Status{model.Pass, model.Panic}, 3},
	} {
		t.Run(scenario.name, func(t *testing.T) {
			dir := t.TempDir()
			fakeRunner(t, dir)
			var tests []test
			for _, input := range scenario.inputs {
				tests = append(tests, test{id: input, input: []byte(input + "\n")})
			}

			records, err := runGroup(context.Background(), "x", tests, 10*time.Second)
			if err != nil {
				t.Fatal(err)
			}
			var got []model.Status
			for _, record := range records {
				got = append(got, record.Actual)
			}
			if last := records[len(records)-1]; scenario.inputs[len(records)-1] == "crash" && last.Details[0].Text != "boom\n" {
				t.Errorf("details of the crash = %v, want what the runner printed", last.Details)
			}
			starts, _ := os.ReadFile(filepath.Join(dir, "starts"))
			if !slices.Equal(got, scenario.want) || bytes.Count(starts, []byte("\n")) != scenario.starts {
				t.Errorf("got %v from %d runner starts, want %v from %d", got, bytes.Count(starts, []byte("\n")), scenario.want, scenario.starts)
			}
		})
	}
}

// fakeRunner writes a runner that, like the real one, takes a file per
// test. It passes every test, but fails "fail", prints no report for "silent"
// and crashes after "crash". It notes each start in dir/starts.
func fakeRunner(t *testing.T, dir string) {
	runner := filepath.Join(dir, "runner")
	write(t, runner, `#!/bin/sh
echo >> "$(dirname "$0")/starts"
shift 2
for input in "$@"; do
	case "$(cat "$input")" in
	fail) echo '{"reference": "a", "actual": ["b"]}' ;;
	silent) ;;
	crash) echo '{"reference": "a", "actual": ["a"]}'; echo boom >&2; exit 1 ;;
	*) echo '{"reference": "a", "actual": ["a"]}' ;;
	esac
done
`)
	os.Chmod(runner, 0o755)
	coretest.SetFlag(t, binary, runner)
}

func write(t *testing.T, path, text string) {
	t.Helper()
	if err := os.MkdirAll(filepath.Dir(path), 0o755); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(path, []byte(text), 0o644); err != nil {
		t.Fatal(err)
	}
}
