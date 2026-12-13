package cli

import (
	"fmt"
	"io"

	"pmt/core"
)

func cmdList(suites []core.Suite, args []string, stdout, stderr io.Writer) int {
	width := 0
	for _, suite := range suites {
		width = max(width, len(suite.Name))
	}
	for _, suite := range suites {
		fmt.Fprintf(stdout, "%-*s  %s\n", width, suite.Name, suite.Help)
	}
	return 0
}
