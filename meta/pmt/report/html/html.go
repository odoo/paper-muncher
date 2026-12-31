// Package html writes a run as a web page.
package html

import (
	"bytes"
	"crypto/sha256"
	"embed"
	"fmt"
	"html/template"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"slices"
	"strings"
	"time"

	"pmt/core"
	"pmt/model"
	"pmt/report"
)

//go:embed report.html
var pageSource string

//go:embed report.css report.js logo.png
var pageFiles embed.FS

var pageTemplate = template.Must(template.New("report").Parse(pageSource))

// Reporter writes a run as a web page: index.html, and the files it uses in a
// folder next to it.
type Reporter struct {
	dir     string
	info    model.RunInfo
	records map[string][]model.Record // by suite
}

var _ core.Reporter = (*Reporter)(nil)

// New returns a Reporter that writes into dir, over the last report there.
func New(dir string) *Reporter {
	return &Reporter{dir: dir, records: map[string][]model.Record{}}
}

const (
	unexpected = iota
	known
	skipped
	passed
)

var groupNames = []string{unexpected: "unexpected", known: "known failures", skipped: "skipped", passed: "passed"}

// What the template gets. A suite, a test and a detail hold the result itself,
// and what the page adds to it. Paths are relative to the report.
type (
	pageView struct {
		Title  string
		Start  time.Time
		Groups []string // names
		Suites []suiteView
	}
	suiteView struct {
		core.SuiteSummary
		Title string
		Tests []testView
	}
	testView struct {
		model.Record
		Details  []detailView
		Images   []string // paths
		PagePath string
	}
	detailView struct {
		model.Detail
		ImagePath string
	}
)

// Differ is true when the page shows a difference map.
func (t testView) Differ() bool {
	return t.Actual == model.Fail && len(t.Images) == 2 && t.Images[0] != t.Images[1]
}

func (t testView) Group() (int, error) {
	switch {
	case t.Mismatch():
		return unexpected, nil
	case t.Actual == model.Pass:
		return passed, nil
	case t.Actual == model.Skip:
		return skipped, nil
	case t.Actual == model.Fail, t.Actual == model.Timeout, t.Actual == model.Panic:
		return known, nil
	default:
		return 0, fmt.Errorf("test %s: no group for the status %v", t.ID, t.Actual)
	}
}

func (r *Reporter) Start(info model.RunInfo) { r.info = info }

func (r *Reporter) SuiteStart(string) {}

func (r *Reporter) Add(record model.Record) {
	r.records[record.Suite] = append(r.records[record.Suite], record)
}

func (r *Reporter) SuiteDone(core.SuiteSummary) {}

// Finish writes the report and the files it shows.
func (r *Reporter) Finish(suites []core.SuiteSummary) error {
	files := filepath.Join(r.dir, "pmt-files")
	if err := os.RemoveAll(files); err != nil {
		return err
	}
	if err := os.CopyFS(files, pageFiles); err != nil {
		return err
	}

	page := pageView{Title: "pmt " + report.RunLine(r.info), Start: r.info.StartedAt, Groups: groupNames}
	for _, summary := range suites {
		suite := suiteView{SuiteSummary: summary, Title: report.SuiteLine(summary)}
		for _, record := range r.records[summary.Name] {
			test, err := r.view(record)
			if err != nil {
				return err
			}
			suite.Tests = append(suite.Tests, test)
		}
		slices.SortFunc(suite.Tests, func(first, second testView) int {
			return strings.Compare(first.ID, second.ID)
		})
		page.Suites = append(page.Suites, suite)
	}

	var out bytes.Buffer
	if err := pageTemplate.Execute(&out, page); err != nil {
		return err
	}
	return os.WriteFile(r.Path(), out.Bytes(), 0o644)
}

// view saves the images and the page of a test, and returns what to show of it.
func (r *Reporter) view(record model.Record) (testView, error) {
	test := testView{Record: record}
	for _, detail := range record.Details {
		view := detailView{Detail: detail}
		var err error
		switch {
		case detail.Image != nil:
			view.ImagePath, err = r.save(detail.Image, "")
			test.Images = append(test.Images, view.ImagePath)
		case detail.Page == nil: // a text, which needs no file
		case detail.Page.File != "":
			test.PagePath, err = r.link(detail.Page.File)
		case detail.Page.Source != "":
			test.PagePath, err = r.save([]byte(detail.Page.Source), ".xhtml")
		default:
			err = fmt.Errorf("test %s: the page of %q has no file and no source", record.ID, detail.Label)
		}
		if err != nil {
			return test, err
		}
		test.Details = append(test.Details, view)
	}
	return test, nil
}

// Path returns where the page is.
func (r *Reporter) Path() string { return filepath.Join(r.dir, "index.html") }

// Open shows the page in the browser.
func (r *Reporter) Open() {
	opener := "xdg-open"
	if runtime.GOOS == "darwin" {
		opener = "open"
	}
	// Not core.Exec, which would close the browser when opener ends.
	exec.Command(opener, r.Path()).Start()
}

// save writes a file for the report to show and returns its path. It is named
// by its content, as most tests that pass share one image with their reference.
func (r *Reporter) save(content []byte, extension string) (string, error) {
	path := fmt.Sprintf("pmt-files/%x%s", sha256.Sum256(content), extension)
	file := filepath.Join(r.dir, path)
	if _, err := os.Stat(file); err == nil {
		return path, nil
	}
	return path, os.WriteFile(file, content, 0o644)
}

// link returns the URL of a file, relative to the report.
func (r *Reporter) link(file string) (string, error) {
	dir, err := filepath.Abs(r.dir)
	if err != nil {
		return "", err
	}
	file, err = filepath.Abs(file)
	if err != nil {
		return "", err
	}
	path, err := filepath.Rel(dir, file)
	return (&url.URL{Path: filepath.ToSlash(path)}).String(), err
}
