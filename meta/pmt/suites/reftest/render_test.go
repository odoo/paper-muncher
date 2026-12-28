package reftest

import (
	"slices"
	"strings"
	"testing"

	"pmt/core/coretest"
)

func TestCaseArguments(t *testing.T) {
	coretest.SetFlag(t, testsDir, "tests")
	for _, test := range []struct {
		name  string
		props map[string]string
		want  string
	}{
		{"plain", nil, "-o out in"},
		{"one header for all", map[string]string{"inputs": "a,b", "header": "h", "header-size": "10px"}, "-o out --header-size 10px --header tests/h tests/a tests/b"},
		{"one of each per input", map[string]string{"inputs": "a,b", "header": "h,none", "footer": "none,f"}, "-o out tests/a --header tests/h tests/b --footer tests/f"},
	} {
		t.Run(test.name, func(t *testing.T) {
			got := caseArguments(testCase{props: test.props}, "in", "out")
			if !slices.Equal(got, strings.Fields(test.want)) {
				t.Errorf("caseArguments = %q, want %q", got, test.want)
			}
		})
	}
}
