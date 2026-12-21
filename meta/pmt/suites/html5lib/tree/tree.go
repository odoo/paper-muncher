// Package tree runs the html5lib tree construction tests.
package tree

import (
	"bytes"
	"context"

	"pmt/core"
	"pmt/suites/html5lib"
)

// Suite runs the html5lib tree construction tests.
var Suite = core.Suite{
	Name: "html5lib-tree",
	Help: "html5lib tree construction tests",
	Jobs: func(ctx context.Context, options core.Options) ([]core.Job, error) {
		return html5lib.Jobs("tree_construction", "tree-construction/*.dat", split, options)
	},
}

// split splits a tree construction file into its tests: a blank line
// separates them, and each starts with a "#data" line.
func split(data []byte) ([][]byte, error) {
	data = bytes.TrimPrefix(data, []byte("#data\n"))
	data = bytes.TrimSuffix(data, []byte("\n"))
	var tests [][]byte
	for body := range bytes.SplitSeq(data, []byte("\n\n#data\n")) {
		tests = append(tests, []byte("#data\n"+string(body)+"\n"))
	}
	return tests, nil
}
