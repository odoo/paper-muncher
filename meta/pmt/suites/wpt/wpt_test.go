package wpt

import (
	"context"
	"os"
	"path/filepath"
	"reflect"
	"strings"
	"testing"

	"pmt/core/coretest"
	"pmt/model"
)

// fakeWpt writes its arguments, then a log where the --log-raw flag says.
const fakeWpt = `#!/bin/sh
echo "$@" > "$0.args"
while [ "$1" != --log-raw ]; do shift; done
cat > "$2" <<'END'
{"action": "test_start", "test": "/css/pass.html"}
{"action": "test_end", "test": "/css/pass.html", "status": "PASS", "message": null}
{"action": "test_end", "test": "/css/fail.html", "status": "FAIL", "message": "differs", "extra": {"reftest_screenshots": [{"screenshot": "YQ=="}, "==", {"screenshot": "Yg=="}]}}
{"action": "test_end", "test": "/css/crash.html", "status": "CRASH", "message": null}
{"action": "test_end", "test": "/css/slow.html", "status": "TIMEOUT", "message": null}
{"action": "test_end", "test": "/css/skip.html", "status": "SKIP", "message": null}
{"action": "test_end", "test": "/css/error.html?x", "status": "ERROR", "message": null}
END
`

func TestRun(t *testing.T) {
	dir := setup(t, fakeWpt)

	records, err := run(context.Background(), 3)
	if err != nil {
		t.Fatal(err)
	}
	page := func(name string) model.Detail {
		return model.Detail{
			Label: "Browser (without the wpt server)",
			Page:  &model.Page{File: filepath.Join(dir, "css", name), Width: "800px", Height: "600px"},
		}
	}
	wantDetails := []model.Detail{{Label: "Actual", Image: []byte("a")}, {Label: "Reference", Image: []byte("b")}, page("fail.html")}
	if !reflect.DeepEqual(records[1].Details, wantDetails) {
		t.Errorf("details of a failed test = %v, want %v", records[1].Details, wantDetails)
	}
	wantDetails = []model.Detail{{Label: "Actual"}, {Label: "Reference"}, page("crash.html")}
	if !reflect.DeepEqual(records[2].Details, wantDetails) {
		t.Errorf("details of a crash = %v, want %v", records[2].Details, wantDetails)
	}
	if details := records[5].Details; len(details) != 2 {
		t.Errorf("details of a test with a ? = %v, want no page", details)
	}

	for index := range records {
		records[index].Details = nil
	}
	want := []model.Record{
		{ID: "/css/pass.html", Actual: model.Pass, Expected: model.Pass},
		{ID: "/css/fail.html", Actual: model.Fail, Expected: model.Pass, Message: "differs"},
		{ID: "/css/crash.html", Actual: model.Panic},
		{ID: "/css/slow.html", Actual: model.Timeout},
		{ID: "/css/skip.html", Actual: model.Skip},
		{ID: "/css/error.html?x", Actual: model.Fail},
	}
	if !reflect.DeepEqual(records, want) {
		t.Errorf("records = %v, want %v", records, want)
	}

	for _, test := range []struct {
		name, wantArgs string
		set            func()
	}{
		{"everything", "--include-file " + *include + " paper_muncher", func() {}},
		{"golden only", "--include-file " + *golden + " paper_muncher", func() { coretest.SetFlag(t, goldenOnly, true) }},
		{"path", "paper_muncher /css/pass.html", func() { coretest.SetFlag(t, path, "/css/pass.html") }},
	} {
		test.set()
		if _, err := run(context.Background(), 3); err != nil {
			t.Fatal(err)
		}
		args, err := os.ReadFile(filepath.Join(dir, "wpt.args"))
		if err != nil {
			t.Fatal(err)
		}
		if !strings.Contains(string(args), "--processes 3 ") {
			t.Errorf("%s: args = %s, want --processes 3", test.name, args)
		}
		if !strings.HasSuffix(strings.TrimSpace(string(args)), test.wantArgs) {
			t.Errorf("%s: args = %s, want them to end with %s", test.name, args, test.wantArgs)
		}
	}
}

func TestRunShowsWhyWptrunnerFailed(t *testing.T) {
	setup(t, "#!/bin/sh\necho Missing hosts file >&2\nexit 1\n")

	_, err := run(context.Background(), 3)
	if err == nil || !strings.Contains(err.Error(), "Missing hosts file") {
		t.Errorf("err = %v, want wptrunner's output", err)
	}
}

// setup puts script in place of wpt, and two tests in the golden file.
func setup(t *testing.T, script string) string {
	t.Helper()
	dir := t.TempDir()
	coretest.SetFlag(t, wptDir, dir)
	coretest.SetFlag(t, include, filepath.Join(dir, "includelist"))
	coretest.SetFlag(t, golden, filepath.Join(dir, "golden"))
	if err := os.WriteFile(filepath.Join(dir, "wpt"), []byte(script), 0o755); err != nil {
		t.Fatal(err)
	}
	if err := os.WriteFile(*golden, []byte("/css/pass.html\n/css/fail.html\n"), 0o644); err != nil {
		t.Fatal(err)
	}
	return dir
}
