package html5lib

import (
	"crypto/sha3"
	"encoding/hex"
	"fmt"
	"os"
	"path/filepath"

	"pmt/model"
)

// test is one html5lib test.
type test struct {
	id       string
	input    []byte // what the runner reads
	expected model.Status
}

// readTests reads every test file matching pattern in the checkout, and
// splits it into tests.
func readTests(pattern string, split func(data []byte) ([][]byte, error)) ([]test, error) {
	paths, err := filepath.Glob(filepath.Join(*testsDir, pattern))
	if err != nil {
		return nil, err
	}
	if len(paths) == 0 {
		return nil, fmt.Errorf("no %s files in %s", pattern, *testsDir)
	}

	var tests []test
	for _, path := range paths {
		data, err := os.ReadFile(path)
		if err != nil {
			return nil, err
		}
		inputs, err := split(data)
		if err != nil {
			return nil, fmt.Errorf("%s: %w", path, err)
		}
		for _, input := range inputs {
			tests = append(tests, test{id: testID(filepath.Base(path), input), input: input})
		}
	}
	return tests, nil
}

// testID names a test by its file and a hash of its input.
func testID(file string, input []byte) string {
	return file + "/" + hex.EncodeToString(sha3.SumSHAKE256(input, 8))
}
