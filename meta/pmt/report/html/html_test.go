package html

import (
	"errors"
	"os"
	"path/filepath"
	"slices"
	"strings"
	"testing"

	"pmt/core"
	"pmt/model"
)

func TestReporter(t *testing.T) {
	dir := t.TempDir()
	reporter := New(dir)
	reporter.Start(model.RunInfo{Commit: "3fa9c2e77", Branch: "main"})
	for _, record := range []model.Record{
		{ID: "ok", Actual: model.Pass, Expected: model.Pass},
		{ID: "bad", Actual: model.Fail, Expected: model.Pass, Details: []model.Detail{
			{Label: "Actual", Image: []byte("pixels")},
			{Label: "Reference", Image: []byte("other pixels")},
			{Label: "Browser", Page: &model.Page{Source: "<html/>", Width: "300px", Height: "200px"}},
			{Label: "Source", Text: "<script>alert(1)</script>"},
		}},
		{ID: "xfail", Actual: model.Fail, Expected: model.Fail, Details: []model.Detail{
			{Label: "Actual", Image: []byte("pixels")},
			{Label: "Reference", Image: []byte("pixels")},
			{Label: "Browser", Page: &model.Page{File: filepath.Join(dir, "..", "a wpt", "x.html")}},
		}},
		{ID: "counted", Actual: model.Fail},
		{ID: "skipped", Actual: model.Skip},
	} {
		record.Suite = "reftest"
		reporter.Add(record)
	}
	summary := core.SuiteSummary{Name: "reftest", Errs: []error{errors.New("no checkout")}}
	if err := reporter.Finish([]core.SuiteSummary{summary}); err != nil {
		t.Fatal(err)
	}

	data, err := os.ReadFile(filepath.Join(dir, "index.html"))
	if err != nil {
		t.Fatal(err)
	}
	page := string(data)
	for _, want := range []string{
		"3fa9c2e on main", "no checkout",
		`class="bad"`,
		`data-group="0" open`, `data-group="1"`, `data-group="2"`, `data-group="3"`,
		`<img src="pmt-files/`, "&lt;script&gt;alert(1)",
		`<iframe src="../a%20wpt/x.html"`,
		`.xhtml" style="--width: 300px; --height: 200px"`,
	} {
		if !strings.Contains(page, want) {
			t.Errorf("the page does not contain %q", want)
		}
	}
	if got := strings.Count(page, "Difference"); got != 1 {
		t.Errorf("%d difference maps, want 1: only for images that differ", got)
	}

	if _, err := os.Stat(filepath.Join(dir, "pmt-files", "report.css")); err != nil {
		t.Error(err)
	}

	var files []string
	paths, _ := filepath.Glob(filepath.Join(dir, "pmt-files", "[0-9a-f]*")) // named by their content
	for _, path := range paths {
		content, err := os.ReadFile(path)
		if err != nil {
			t.Fatal(err)
		}
		files = append(files, string(content))
	}
	slices.Sort(files)
	if want := []string{"<html/>", "other pixels", "pixels"}; !slices.Equal(files, want) {
		t.Errorf("files = %q, want each one once: %q", files, want)
	}
}

func TestReporterRefusesWhatItDoesNotKnow(t *testing.T) {
	for want, record := range map[string]model.Record{
		"no group for the status UNSET": {ID: "a"},
		"no file and no source":         {ID: "a", Actual: model.Pass, Details: []model.Detail{{Label: "Browser", Page: &model.Page{}}}},
	} {
		reporter := New(t.TempDir())
		reporter.Add(record)
		err := reporter.Finish([]core.SuiteSummary{{}})
		if err == nil || !strings.Contains(err.Error(), want) {
			t.Errorf("err = %v, want %q", err, want)
		}
	}
}
