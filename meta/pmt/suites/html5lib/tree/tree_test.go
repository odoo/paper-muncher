package tree

import (
	"slices"
	"testing"
)

func TestSplit(t *testing.T) {
	data := "#data\n<p>\n\n#document\n| <html>\n\n#data\n<b>\n#document\n| <b>\n"
	got, err := split([]byte(data))
	if err != nil {
		t.Fatal(err)
	}
	want := []string{
		"#data\n<p>\n\n#document\n| <html>\n",
		"#data\n<b>\n#document\n| <b>\n",
	}
	if !slices.EqualFunc(got, want, func(test []byte, text string) bool { return string(test) == text }) {
		t.Errorf("split = %q, want %q", got, want)
	}
}
