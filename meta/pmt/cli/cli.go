package cli

import (
	"fmt"
	"io"
	"strings"

	"pmt/core"
)

type command struct {
	name    string
	summary string // one line for the usage
	run     func(suites []core.Suite, args []string, stdout, stderr io.Writer) int
}

// commands are the commands pmt knows. The usage shows them in this order.
var commands = []command{
	{"run", `run suites and report the results, see "pmt run -h"`, cmdRun},
	{"list", "list the suites", cmdList},
}

// Run runs the command named in args and returns pmt's exit code.
// suites are the suites pmt knows.
func Run(args []string, suites []core.Suite, stdout, stderr io.Writer) int {
	if len(args) == 0 {
		fmt.Fprint(stderr, usage())
		return 2
	}
	for _, entry := range commands {
		if entry.name == args[0] {
			return entry.run(suites, args[1:], stdout, stderr)
		}
	}
	fmt.Fprintf(stderr, "unknown command %q\n\n%s", args[0], usage())
	return 2
}

func usage() string {
	var text strings.Builder
	text.WriteString("usage: pmt <command> [arguments]\n\ncommands:\n")
	width := 0
	for _, entry := range commands {
		width = max(width, len(entry.name))
	}
	for _, entry := range commands {
		fmt.Fprintf(&text, "  %-*s  %s\n", width, entry.name, entry.summary)
	}
	return text.String()
}
