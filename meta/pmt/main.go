package main

import (
	"os"

	"pmt/cli"
	"pmt/core"
	"pmt/suites/html5lib/tokenizer"
	"pmt/suites/html5lib/tree"
	"pmt/suites/reftest"
	"pmt/suites/wpt"
)

// suites are the suites pmt knows. List shows them in this order.
var suites = []core.Suite{tokenizer.Suite, tree.Suite, reftest.Suite, wpt.Suite}

func main() {
	os.Exit(cli.Run(os.Args[1:], suites, os.Stdout, os.Stderr))
}
