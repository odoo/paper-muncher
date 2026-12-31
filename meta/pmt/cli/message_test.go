package cli

import (
	"os"
	"path/filepath"
	"strings"
	"testing"

	"pmt/core"
	"pmt/core/coretest"
	"pmt/model"
)

func TestRunEndsWithAMessage(t *testing.T) {
	dir := t.TempDir()
	for name, text := range map[string]string{"nice.inc": "\"well done \\\\o/\",\n", "witty.inc": "\"oops\"\n"} {
		if err := os.WriteFile(filepath.Join(dir, name), []byte(text), 0o644); err != nil {
			t.Fatal(err)
		}
	}
	suites := []core.Suite{
		suiteReturning("ok", nil, model.Record{ID: "a", Actual: model.Pass}),
		suiteReturning("bad", nil, model.Record{ID: "a", Actual: model.Fail, Expected: model.Pass}),
	}

	coretest.SetFlag(t, messagesDir, dir)
	for suite, want := range map[string]string{"ok": `// well done \o/`, "bad": "// oops"} {
		if _, stdout, _ := runCLI(suites, "run", suite); !strings.Contains(stdout, want+"\n") {
			t.Errorf("%s: stdout = %q, want %q", suite, stdout, want)
		}
	}

	coretest.SetFlag(t, messagesDir, "")
	if _, stdout, _ := runCLI(suites, "run", "ok"); strings.Contains(stdout, "//") {
		t.Errorf("stdout = %q, want no message without the files", stdout)
	}
}
