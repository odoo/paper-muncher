package html5lib

import "testing"

func TestTestID(t *testing.T) {
	// The xfail files hold these IDs, they must not change.
	input := `{"description": "Correct Doctype lowercase", "input": "<!DOCTYPE html>", "output": [["DOCTYPE", "html", null, null, true]]}`
	if got, want := testID("test1.test", []byte(input)), "test1.test/21c7ea3d78b87cd6"; got != want {
		t.Errorf("testID = %q, want %q", got, want)
	}
}
