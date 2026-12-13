package cli

import (
	"flag"
	"fmt"
	"io"
	"time"

	"pmt/core"
)

// runOptions holds what run's own flags set.
type runOptions struct {
	workers int
	timeout time.Duration
}

// runFlags defines run's own flags. A new flag is a field in runOptions and
// a line here.
func runFlags(options *runOptions) *flag.FlagSet {
	flags := flag.NewFlagSet("run", flag.ContinueOnError)
	flags.IntVar(&options.workers, "j", 0, "how many jobs run at the same time, 0 means the number of CPUs")
	flags.DurationVar(&options.timeout, "timeout", 10*time.Second, "time limit of one test")
	return flags
}

// joinFlags returns one flag set that parses own and every suite's flags.
// Its usage prints runUsage, then each set's flags under the set's name.
func joinFlags(own *flag.FlagSet, suites []core.Suite, stderr io.Writer) *flag.FlagSet {
	sets := []*flag.FlagSet{own}
	for _, suite := range suites {
		if suite.Flags != nil {
			sets = append(sets, suite.Flags)
		}
	}

	joined := flag.NewFlagSet("run", flag.ContinueOnError)
	joined.SetOutput(stderr)
	for _, set := range sets {
		set.SetOutput(stderr)
		set.VisitAll(func(definition *flag.Flag) {
			joined.Var(definition.Value, definition.Name, definition.Usage)
		})
	}
	joined.Usage = func() {
		fmt.Fprint(stderr, runUsage)
		for _, set := range sets {
			fmt.Fprintf(stderr, "\n%s flags:\n", set.Name())
			set.PrintDefaults()
		}
	}
	return joined
}
