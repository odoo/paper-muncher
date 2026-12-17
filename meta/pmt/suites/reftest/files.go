package reftest

import (
	"fmt"
	"io/fs"
	"os"
	"regexp"
	"strings"
)

// findFiles returns the .xhtml files under dir whose path, relative to dir,
// matches filter.
func findFiles(dir, filter string) ([]string, error) {
	pattern, err := regexp.Compile(filter)
	if err != nil {
		return nil, err
	}
	var files []string
	err = fs.WalkDir(os.DirFS(dir), ".", func(file string, entry fs.DirEntry, err error) error {
		if err == nil && !entry.IsDir() && strings.HasSuffix(file, ".xhtml") && pattern.MatchString(file) {
			files = append(files, file)
		}
		return err
	})
	if err != nil {
		return nil, fmt.Errorf("%s: %w", dir, err)
	}
	return files, nil
}
