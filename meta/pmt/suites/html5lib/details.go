package html5lib

import (
	"encoding/json"
	"fmt"
	"reflect"
	"strings"

	"pmt/core"
	"pmt/model"
)

// details returns what the report shows of a test. line is what the runner
// printed for it.
func details(test test, outcome core.Outcome, line []byte) []model.Detail {
	input := model.Detail{Label: "Input", Text: string(test.input)}
	if outcome.Failure != model.Unset {
		return []model.Detail{{Label: "Stderr", Text: string(outcome.Stderr)}, input}
	}
	var result report
	if err := json.Unmarshal(line, &result); err != nil {
		return []model.Detail{input}
	}
	reference := model.Detail{Label: "Reference", Text: readable(result.Reference)}
	if len(result.Actual) == 0 {
		return []model.Detail{reference, input}
	}
	// A tokenizer test can run in several states, each with its own output.
	// Show the first that differs from the reference, if any.
	shown := 0
	for index, actual := range result.Actual {
		if !reflect.DeepEqual(actual, result.Reference) {
			shown = index
			break
		}
	}
	label := "Actual"
	if len(result.Actual) > 1 {
		label = fmt.Sprintf("Actual (output %d of %d)", shown+1, len(result.Actual))
	}
	return []model.Detail{{Label: label, Text: readable(result.Actual[shown])}, reference, input}
}

// readable returns a tree as it is, and tokens as indented JSON.
func readable(output any) string {
	if tree, ok := output.(string); ok {
		return tree
	}
	var text strings.Builder
	encoder := json.NewEncoder(&text)
	encoder.SetEscapeHTML(false)
	encoder.SetIndent("", "  ")
	encoder.Encode(output)
	return text.String()
}
