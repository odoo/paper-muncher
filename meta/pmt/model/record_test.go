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

func TestStatusString(t *testing.T) {
	for status, want := range map[Status]string{
		Unset:      "UNSET",
		Pass:       "PASS",
		Fail:       "FAIL",
		Skip:       "SKIP",
		Timeout:    "TIMEOUT",
		Panic:      "PANIC",
		Status(42): "UNKNOWN STATUS(42)",
	} {
		if got := status.String(); got != want {
			t.Errorf("Status(%d).String() = %q, want %q", int(status), got, want)
		}
	}
}
