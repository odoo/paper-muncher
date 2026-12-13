// Package reftest renders each test and its reference and compares the images.
package reftest

import (
	"context"

	"pmt/core"
)

// Suite runs the reftests.
var Suite = core.Suite{
	Name: "reftest",
	Help: "renders each test and its reference and compares them",
	Jobs: jobs,
}

func jobs(ctx context.Context, options core.Options) ([]core.Job, error) {
	return nil, nil // TODO: Act 1
}
