package reftest

import (
	"context"
	"maps"
	"os"
	"path/filepath"
	"reflect"
	"testing"
	"time"

	"pmt/core"
	"pmt/core/coretest"
	"pmt/model"
)

var (
	image   = rendering{image: []byte("a")}
	other   = rendering{image: []byte("b")}
	crashed = rendering{failure: model.Panic, message: "panic: boom", stderr: "panic: boom\nbacktrace"}
	hung    = rendering{failure: model.Timeout, message: "timed out after 10s"}
)

func TestCompare(t *testing.T) {
	for _, test := range []struct {
		name              string
		tag               string
		reference, result rendering
		want              model.Status
		message           string
	}{
		{"rendering, same image", "rendering", image, image, model.Pass, ""},
		{"rendering, other image", "rendering", image, other, model.Fail, "differs from the reference"},
		{"error, other image", "error", image, other, model.Pass, ""},
		{"error, same image", "error", image, image, model.Fail, "same as the reference, but must look different"},
		{"case crashed", "error", image, crashed, model.Panic, "panic: boom"},
		{"case timed out", "rendering", image, hung, model.Timeout, "timed out after 10s"},
		{"reference crashed", "rendering", crashed, crashed, model.Panic, "reference: panic: boom"},
		{"reference timed out", "rendering", hung, image, model.Timeout, "reference: timed out after 10s"},
	} {
		t.Run(test.name, func(t *testing.T) {
			got, message := compare(test.tag, test.reference, test.result)
			if got != test.want || message != test.message {
				t.Errorf("compare = %v %q, want %v %q", got, message, test.want, test.message)
			}
		})
	}
}

func TestVerdictXfail(t *testing.T) {
	xfail := map[string]string{"xfail": "true"}
	onCase := testCase{id: "x#a.1", tag: "rendering", props: xfail}
	for _, test := range []struct {
		name             string
		result           rendering
		actual, expected model.Status
		message          string
	}{
		{"passes", image, model.Pass, model.Fail, `passes now, remove xfail="true"`},
		{"fails", other, model.Fail, model.Fail, "differs from the reference"},
		{"crashes", crashed, model.Panic, model.Fail, "panic: boom"},
	} {
		t.Run(test.name, func(t *testing.T) {
			record := verdict(testBlock{}, onCase, image, test.result)
			if record.Actual != test.actual || record.Expected != test.expected || record.Message != test.message {
				t.Errorf("verdict = %v (expected %v) %q, want %v (expected %v) %q",
					record.Actual, record.Expected, record.Message, test.actual, test.expected, test.message)
			}
		})
	}

	onBlock := verdict(testBlock{props: xfail}, testCase{tag: "rendering"}, image, other)
	if onBlock.Expected != model.Fail {
		t.Errorf("xfail on the block: Expected = %v, want %v", onBlock.Expected, model.Fail)
	}
}

func TestVerdictShowsTheImages(t *testing.T) {
	page := testCase{tag: "rendering", props: map[string]string{"help": "a box"}, document: "<html/>"}
	want := []model.Detail{
		{Label: "Help", Text: "a box"},
		{Label: "Actual", Image: other.image},
		{Label: "Reference", Image: image.image},
		{Label: "Browser", Page: &model.Page{Source: "<!DOCTYPE html>\n<html/>", Width: "300px", Height: "200px"}},
		{Label: "Source", Text: "<html/>"},
	}
	block := testBlock{props: map[string]string{"width": "300px"}}
	if details := verdict(block, page, image, other).Details; !reflect.DeepEqual(details, want) {
		t.Errorf("details = %v, want %v", details, want)
	}

	for _, name := range []string{"inputs", "header", "footer"} {
		withFile := testCase{tag: "rendering", props: map[string]string{name: "a.html"}, document: "<own/>"}
		browser := verdict(testBlock{reference: page}, withFile, image, other).Details[2]
		if browser.Label != "Browser (reference)" || browser.Page.Source != "<!DOCTYPE html>\n<html/>" {
			t.Errorf("with %s: browser shows %v, want the reference", name, browser)
		}
	}

	mustDiffer := verdict(testBlock{}, testCase{tag: "error"}, image, image).Details[1]
	if want := "Reference (must look different)"; mustDiffer.Label != want {
		t.Errorf("label of an <error> reference = %q, want %q", mustDiffer.Label, want)
	}

	for _, details := range [][]model.Detail{
		verdict(testBlock{}, page, image, crashed).Details,
		verdict(testBlock{}, page, crashed, image).Details,
	} {
		if want := (model.Detail{Label: "Stderr", Text: crashed.stderr}); !reflect.DeepEqual(details[0], want) {
			t.Errorf("after a crash: first detail = %v, want %v", details[0], want)
		}
	}
}

// fakePaperMuncher writes each page as its own image. A page that says crash
// or hang does so, and one that says nothing gets no image when it is alone.
const fakePaperMuncher = `#!/bin/sh
for argument; do
	[ "$previous" = -o ] && output=$argument
	case $argument in *.xhtml) pages="$pages $argument" ;; esac
	previous=$argument
done
for page in $pages; do
	if grep -q crash $page; then echo "panic: boom" >&2; exit 1; fi
	if grep -q hang $page; then exec sleep 60; fi
	case $output in
	*/) cp $page $output$(basename $page .xhtml).bmp ;;
	*) grep -q nothing $page || cp $page $output ;;
	esac
done
`

func TestJobs(t *testing.T) {
	dir := t.TempDir()
	coretest.SetFlag(t, testsDir, dir)
	coretest.SetFlag(t, core.PaperMuncher, filepath.Join(dir, "paper-muncher"))
	if err := os.WriteFile(*core.PaperMuncher, []byte(fakePaperMuncher), 0o755); err != nil {
		t.Fatal(err)
	}
	page := `<tests>
	<test name="together"><rendering>a</rendering><rendering>a</rendering><error>a</error></test>
	<test name="fallback"><rendering>a</rendering><rendering>crash</rendering><rendering>hang</rendering><rendering>a</rendering></test>
	<test name="no image"><rendering>nothing</rendering><rendering>nothing</rendering><rendering>crash</rendering></test>
	<test name="xfail" xfail="true"><rendering>a</rendering><rendering>b</rendering><rendering>crash</rendering></test>
	<test name="skip" skip="true"><rendering>a</rendering><rendering>crash</rendering></test>
</tests>`
	if err := os.WriteFile(filepath.Join(dir, "x.xhtml"), []byte(page), 0o644); err != nil {
		t.Fatal(err)
	}

	jobs, err := jobs(context.Background(), core.Options{Timeout: time.Second / 4})
	if err != nil {
		t.Fatal(err)
	}
	got := map[string]string{}
	for _, job := range jobs {
		records, err := job.Run(context.Background())
		if err != nil {
			t.Fatal(err)
		}
		for _, record := range records {
			got[record.ID] = record.Actual.String() + " " + record.Expected.String()
			if record.ID == "x.xhtml#fallback.1" && record.Details[0].Text != "panic: boom\n" {
				t.Errorf("details of a crash = %v, want what paper-muncher printed first", record.Details)
			}
		}
	}
	want := map[string]string{
		"x.xhtml#together.1": "PASS PASS",
		"x.xhtml#together.2": "FAIL PASS",
		"x.xhtml#fallback.1": "PANIC PASS",
		"x.xhtml#fallback.2": "TIMEOUT PASS",
		"x.xhtml#fallback.3": "PASS PASS",
		"x.xhtml#no image.1": "PANIC PASS",
		"x.xhtml#no image.2": "PANIC PASS",
		"x.xhtml#xfail.1":    "FAIL FAIL",
		"x.xhtml#xfail.2":    "PANIC FAIL",
		"x.xhtml#skip.1":     "SKIP UNSET",
	}
	if !maps.Equal(got, want) {
		t.Errorf("records =\n%v\nwant\n%v", got, want)
	}
}
