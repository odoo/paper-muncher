package model

import "testing"

func TestMismatch(t *testing.T) {
	for _, test := range []struct {
		name             string
		actual, expected Status
		want             bool
	}{
		{"pass as expected", Pass, Pass, false},
		{"regression", Fail, Pass, true},
		{"known failure (xfail)", Fail, Fail, false},
		{"xfail now passes", Pass, Fail, true},
		{"crash on an xfail test", Panic, Fail, true},
		{"new hang", Timeout, Pass, true},
		{"no expectation (wpt)", Fail, Unset, false},
		{"skipped", Skip, Pass, false},
	} {
		t.Run(test.name, func(t *testing.T) {
			record := Record{Actual: test.actual, Expected: test.expected}
			if got := record.Mismatch(); got != test.want {
				t.Errorf("Mismatch() = %v, want %v (actual %v, expected %v)", got, test.want, test.actual, test.expected)
			}
		})
	}
}
