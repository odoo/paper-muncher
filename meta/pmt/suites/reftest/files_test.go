package reftest

import (
	"os"
	"path/filepath"
	"slices"
	"testing"
)

func TestFindFiles(t *testing.T) {
	dir := t.TempDir()
	for _, file := range []string{"a.html", "a.xhtml", "css/display/display-flex.xhtml", "css/display/grid.xhtml", "css/flex-1.xhtml", "print/footer.xhtml"} {
		if err := os.MkdirAll(filepath.Join(dir, filepath.Dir(file)), 0o755); err != nil {
			t.Fatal(err)
		}
		if err := os.WriteFile(filepath.Join(dir, file), nil, 0o644); err != nil {
			t.Fatal(err)
		}
	}

	for _, test := range []struct {
		filter string
		want   []string
	}{
		{"", []string{"a.xhtml", "css/display/display-flex.xhtml", "css/display/grid.xhtml", "css/flex-1.xhtml", "print/footer.xhtml"}},
		{"flex", []string{"css/display/display-flex.xhtml", "css/flex-1.xhtml"}},
		{"css/display/", []string{"css/display/display-flex.xhtml", "css/display/grid.xhtml"}},
		{"grid|footer", []string{"css/display/grid.xhtml", "print/footer.xhtml"}},
		{"^css/[^/]*$", []string{"css/flex-1.xhtml"}},
		{"nope", nil},
	} {
		got, err := findFiles(dir, test.filter)
		if err != nil {
			t.Fatal(err)
		}
		if !slices.Equal(got, test.want) {
			t.Errorf("findFiles(%q) = %q, want %q", test.filter, got, test.want)
		}
	}

	if _, err := findFiles(dir, "["); err == nil {
		t.Error("a bad filter gave no error")
	}
}
