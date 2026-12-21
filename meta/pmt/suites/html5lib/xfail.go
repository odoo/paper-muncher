package html5lib

import (
	"os"
	"slices"
	"strings"

	"pmt/model"
)

// readXfail returns the IDs of the tests known to fail.
func readXfail(path string) ([]string, error) {
	data, err := os.ReadFile(path)
	return strings.Fields(string(data)), err
}

// writeXfail lists the tests that failed. A crash is never a new known failure,
// but a known failure that crashes stays one.
func writeXfail(path string, records []model.Record) error {
	var lines []string
	for _, record := range records {
		knownCrash := record.Expected == model.Fail && record.Actual != model.Pass
		if record.Actual == model.Fail || knownCrash {
			lines = append(lines, record.ID+"\n")
		}
	}
	slices.Sort(lines)
	return os.WriteFile(path, []byte(strings.Join(lines, "")), 0o644)
}
