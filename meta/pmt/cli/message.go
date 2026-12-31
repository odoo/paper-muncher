package cli

import (
	"math/rand/v2"
	"os"
	"path/filepath"
	"strconv"
	"strings"
)

// message picks a line of Karm's nice.inc, or of witty.inc when the run failed.
// It is only for fun: without the files there is no message.
func message(dir string, failed bool) string {
	name := "nice.inc"
	if failed {
		name = "witty.inc"
	}
	data, err := os.ReadFile(filepath.Join(dir, name))
	if err != nil {
		return ""
	}
	lines := strings.Split(strings.TrimSpace(string(data)), "\n")
	line := lines[rand.IntN(len(lines))] // "a message",
	text, _ := strconv.Unquote(strings.TrimSuffix(line, ","))
	return text
}
