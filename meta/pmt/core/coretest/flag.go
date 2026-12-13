// Package coretest helps to test suites.
package coretest

import "testing"

// SetFlag changes a flag until the test ends.
func SetFlag[T any](t *testing.T, flag *T, value T) {
	old := *flag
	*flag = value
	t.Cleanup(func() { *flag = old })
}
