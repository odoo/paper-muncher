// Package tokenizer runs the html5lib tokenizer tests.
package tokenizer

import (
	"context"
	"encoding/json"

	"pmt/core"
	"pmt/suites/html5lib"
)

// Suite runs the html5lib tokenizer tests.
var Suite = core.Suite{
	Name: "html5lib-tokenizer",
	Help: "html5lib tokenizer tests",
	Jobs: func(ctx context.Context, options core.Options) ([]core.Job, error) {
		return html5lib.Jobs("tokenizer", "tokenizer/*.test", split, options)
	},
}

// split splits a tokenizer file into its tests, each kept as it is written
// in the file.
func split(data []byte) ([][]byte, error) {
	var file struct {
		Tests []json.RawMessage `json:"tests"`
	}

	if err := json.Unmarshal(data, &file); err != nil {
		return nil, err
	}
	var tests [][]byte
	for _, test := range file.Tests {
		tests = append(tests, test)
	}

	return tests, nil
}
