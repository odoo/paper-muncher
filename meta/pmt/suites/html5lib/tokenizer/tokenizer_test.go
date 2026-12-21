package tokenizer

import (
	"slices"
	"testing"
)

func TestSplit(t *testing.T) {
	data := `{"tests": [
		{"input":"<a>",
		 "output": []},
		{"input": "b", "output": []}
	]}`
	got, err := split([]byte(data))
	if err != nil {
		t.Fatal(err)
	}
	// Kept as written, line breaks and all: the IDs hash these bytes.
	want := []string{"{\"input\":\"<a>\",\n\t\t \"output\": []}", `{"input": "b", "output": []}`}
	if !slices.EqualFunc(got, want, func(test []byte, text string) bool { return string(test) == text }) {
		t.Errorf("split = %q, want %q", got, want)
	}

	if _, err := split([]byte("{")); err == nil {
		t.Error("split of broken JSON: err = nil, want an error")
	}
}
