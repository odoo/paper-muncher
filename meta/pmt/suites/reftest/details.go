package reftest

import (
	"cmp"

	"pmt/model"
)

// details returns what the report shows of a case.
func details(block testBlock, testCase testCase, reference, result rendering) []model.Detail {
	var shown []model.Detail
	if stderr := cmp.Or(reference.stderr, result.stderr); stderr != "" {
		shown = append(shown, model.Detail{Label: "Stderr", Text: stderr})
	}
	if help := testCase.props["help"]; help != "" {
		shown = append(shown, model.Detail{Label: "Help", Text: help})
	}
	referenceLabel := "Reference"
	if testCase.tag == "error" {
		referenceLabel = "Reference (must look different)"
	}
	shown = append(shown,
		model.Detail{Label: "Actual", Image: result.image},
		model.Detail{Label: referenceLabel, Image: reference.image},
	)
	// A browser can't add a header or join inputs: it shows the reference instead.
	page, browserLabel := testCase, "Browser"
	if usesOtherFiles(testCase) {
		page, browserLabel = block.reference, "Browser (reference)"
	}
	width, height := pageSize(block)
	return append(shown,
		model.Detail{Label: browserLabel, Page: &model.Page{Source: pageSource(page), Width: width, Height: height}},
		model.Detail{Label: "Source", Text: testCase.document},
	)
}
