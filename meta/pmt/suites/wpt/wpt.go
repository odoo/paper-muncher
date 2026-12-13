// Package wpt runs the web-platform-tests reftests with wptrunner.
package wpt

import (
	"context"

	"pmt/core"
)

// Suite runs the web-platform-tests.
var Suite = core.Suite{
	Name: "wpt",
	Help: "web-platform-tests reftests, run with wptrunner",
	Jobs: jobs,
}

func jobs(ctx context.Context, options core.Options) ([]core.Job, error) {
	return nil, nil // TODO: Act 1
}
