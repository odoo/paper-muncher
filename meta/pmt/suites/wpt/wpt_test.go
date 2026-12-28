package wpt

import (
	"context"
	"os"
	"path/filepath"
	"slices"
	"strings"
	"testing"

	"pmt/core/coretest"
	"pmt/model"
)

// fakeWpt writes its arguments, then a report where the --log-wptreport flag says.
const fakeWpt = `#!/bin/sh
echo "$@" > "$0.args"
while [ "$1" != --log-wptreport ]; do shift; done
cat > "$2" <<'END'
{"results": [
	{"test": "/css/pass.html", "status": "PASS", "message": null},
	{"test": "/css/fail.html", "status": "FAIL", "message": "differs"},
	{"test": "/css/crash.html", "status": "CRASH", "message": null},
	{"test": "/css/slow.html", "status": "TIMEOUT", "message": null},
	{"test": "/css/skip.html", "status": "SKIP", "message": null},
	{"test": "/css/error.html", "status": "ERROR", "message": null}
]}
END
`

func TestRun(t *testing.T) {
	dir := setup(t, fakeWpt)

	records, err := run(context.Background(), 3)
	if err != nil {
		t.Fatal(err)
	}
	want := []model.Record{
		{ID: "/css/pass.html", Actual: model.Pass, Expected: model.Pass},
		{ID: "/css/fail.html", Actual: model.Fail, Expected: model.Pass, Message: "differs"},
		{ID: "/css/crash.html", Actual: model.Panic},
		{ID: "/css/slow.html", Actual: model.Timeout},
		{ID: "/css/skip.html", Actual: model.Skip},
		{ID: "/css/error.html", Actual: model.Fail},
	}
	if !slices.Equal(records, want) {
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

func TestGoldenTestThatDidNotRun(t *testing.T) {
	setup(t, fakeWpt)
	if err := os.WriteFile(*golden, []byte("/css/renamed.html\n"), 0o644); err != nil {
		t.Fatal(err)
	}

	_, err := run(context.Background(), 3)
	if err == nil || !strings.Contains(err.Error(), "/css/renamed.html") {
		t.Errorf("err = %v, want the golden test that did not run", err)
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
