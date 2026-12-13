// Package html5lib runs the html5lib tokenizer and tree construction tests.
package html5lib

import (
	"context"

	"pmt/core"
)

// Suite runs the html5lib tests.
var Suite = core.Suite{
	Name: "html5lib",
	Help: "html5lib tokenizer and tree construction tests",
	Jobs: jobs,
}

func jobs(ctx context.Context, options core.Options) ([]core.Job, error) {
	return nil, nil // TODO: Act 1
}
