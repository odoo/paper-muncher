package wpt

import (
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"

	"pmt/model"
)

// event is a line of wptrunner's raw log.
type event struct {
	Action  string // "test_end" when a test ended
	Test    string
	Status  string
	Message string
	Extra   struct {
		// The test's image, "==" or "!=", and the reference's image.
		Screenshots []json.RawMessage `json:"reftest_screenshots"`
	}
}

// readLog returns how each test did, and what the report shows of it.
func readLog(logPath string) ([]model.Record, error) {
	data, err := os.ReadFile(logPath)
	if err != nil {
		return nil, err
	}
	var records []model.Record
	for line := range bytes.Lines(data) {
		var result event
		if err := json.Unmarshal(line, &result); err != nil {
			return nil, fmt.Errorf("wptrunner's log: %w", err)
		}
		if result.Action != "test_end" {
			continue
		}
		shown, err := details(result)
		if err != nil {
			return nil, fmt.Errorf("wptrunner's screenshots of %s: %w", result.Test, err)
		}
		records = append(records, model.Record{
			ID: result.Test, Actual: pmtStatus(result.Status), Message: result.Message, Details: shown,
		})
	}
	return records, nil
}

func pmtStatus(wptStatus string) model.Status {
	switch wptStatus {
	case "PASS":
		return model.Pass
	case "SKIP":
		return model.Skip
	case "TIMEOUT":
		return model.Timeout
	case "CRASH":
		return model.Panic
	default:
		return model.Fail
	}
}

// details returns what the report shows of a test.
func details(result event) ([]model.Detail, error) {
	logged := result.Extra.Screenshots
	var actual, reference struct{ Screenshot []byte }
	if len(logged) == 3 { // not when paper-muncher crashed
		err := errors.Join(json.Unmarshal(logged[0], &actual), json.Unmarshal(logged[2], &reference))
		if err != nil {
			return nil, err
		}
	}
	shown := []model.Detail{
		{Label: "Actual", Image: actual.Screenshot},
		{Label: "Reference", Image: reference.Screenshot},
	}
	// "page.html?width=10" is page.html with a setting, which a file path can't carry.
	if !strings.Contains(result.Test, "?") {
		shown = append(shown, model.Detail{
			Label: "Browser (without the wpt server)",
			Page:  &model.Page{File: filepath.Join(*wptDir, result.Test), Width: "800px", Height: "600px"},
		})
	}
	return shown, nil
}
