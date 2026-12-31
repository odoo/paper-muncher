package reftest

import (
	"cmp"
	"context"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"time"

	"pmt/core"
	"pmt/model"
)

// rendering is what paper-muncher did with one case.
type rendering struct {
	image   []byte       // nil when paper-muncher made no image
	failure model.Status // Timeout or Panic, when there is no image
	message string
	stderr  string // what it printed when it failed
}

// render runs paper-muncher on one case. The error is about pmt itself, such
// as a missing paper-muncher, never about how the case rendered.
func render(ctx context.Context, block testBlock, testCase testCase, dir string, timeout time.Duration) (rendering, error) {
	input, err := writePage(dir, testCase)
	if err != nil {
		return rendering{}, err
	}
	// Not the name renderTogether uses, which may have left an image behind.
	output := filepath.Join(dir, fmt.Sprintf("%d-alone.bmp", testCase.number))

	outcome, err := core.Exec(ctx, core.Cmd{
		Name:    *core.PaperMuncher,
		Args:    append(blockArguments(block), caseArguments(testCase, input, output)...),
		Timeout: timeout,
	})
	if err != nil {
		return rendering{}, err
	}

	if outcome.Failure != model.Unset {
		return rendering{failure: outcome.Failure, message: outcome.Message, stderr: string(outcome.Stderr)}, nil
	}

	image, err := os.ReadFile(output)
	if errors.Is(err, os.ErrNotExist) {
		return rendering{failure: model.Panic, message: "paper-muncher wrote no image", stderr: string(outcome.Stderr)}, nil
	}
	if err != nil {
		return rendering{}, err
	}
	return rendering{image: image}, nil
}

// renderTogether renders all the cases of a block in one paper-muncher
// process, or returns nil when it cannot.
func renderTogether(ctx context.Context, block testBlock, cases []testCase, dir string, timeout time.Duration) ([]rendering, error) {
	var pages []string
	for _, testCase := range cases {
		if usesOtherFiles(testCase) {
			return nil, nil // it needs a command line of its own
		}
		page, err := writePage(dir, testCase)
		if err != nil {
			return nil, err
		}
		pages = append(pages, page)
	}

	args := append(blockArguments(block), "--batch", "separate", "-f", "public.bmp", "-o", dir+string(filepath.Separator))
	outcome, err := core.Exec(ctx, core.Cmd{
		Name:    *core.PaperMuncher,
		Args:    append(args, pages...),
		Timeout: timeout * time.Duration(len(cases)),
	})
	if err != nil {
		return nil, err
	}
	if outcome.Failure != model.Unset {
		return nil, nil
	}

	var renderings []rendering
	for _, testCase := range cases {
		image, err := os.ReadFile(filepath.Join(dir, fmt.Sprintf("%d.bmp", testCase.number)))
		if err != nil {
			return nil, nil
		}
		renderings = append(renderings, rendering{image: image})
	}
	return renderings, nil
}

// writePage writes a case's page into dir and returns its path.
func writePage(dir string, testCase testCase) (string, error) {
	page := filepath.Join(dir, fmt.Sprintf("%d.xhtml", testCase.number))
	return page, os.WriteFile(page, []byte(pageSource(testCase)), 0o644)
}

// usesOtherFiles reports whether paper-muncher gets more than the case's page.
func usesOtherFiles(testCase testCase) bool {
	return testCase.props["inputs"] != "" || testCase.props["header"] != "" || testCase.props["footer"] != ""
}

func pageSource(testCase testCase) string {
	return "<!DOCTYPE html>\n" + testCase.document
}

// pageSize returns the width and height the cases of a block render at.
func pageSize(block testBlock) (string, string) {
	return cmp.Or(block.props["width"], "200px"), cmp.Or(block.props["height"], "200px")
}

// blockArguments gives paper-muncher the settings every case of a block
// shares.
func blockArguments(block testBlock) []string {
	args := []string{"--feature", "*=on", "wkhtmltopdf-quirks-*=off"}
	args = append(args, strings.Fields(block.props["features"])...)
	args = append(args, "--quiet")
	width, height := pageSize(block)
	args = append(args, "--width", width, "--height", height)
	for _, name := range []string{"flow", "margins", "scale"} {
		if value := block.props[name]; value != "" {
			args = append(args, "--"+name, value)
		}
	}
	return args
}

// caseArguments gives paper-muncher one case's own settings, its output and
// its inputs.
func caseArguments(testCase testCase, input, output string) []string {
	inputs := []string{input}
	if list := testCase.props["inputs"]; list != "" {
		inputs = nil
		for _, file := range strings.Split(list, ",") {
			inputs = append(inputs, filepath.Join(*testsDir, file))
		}
	}

	// One header or footer goes with every input, a list gives one per input.
	args := []string{"-o", output}
	for _, name := range []string{"header", "footer"} {
		if size := testCase.props[name+"-size"]; size != "" {
			args = append(args, "--"+name+"-size", size)
		}
		if file := testCase.props[name]; file != "" && !strings.Contains(file, ",") {
			args = append(args, "--"+name, filepath.Join(*testsDir, file))
		}
	}
	for index, file := range inputs {
		args = append(args, file)
		for _, name := range []string{"header", "footer"} {
			files := strings.Split(testCase.props[name], ",")
			if len(files) > 1 && index < len(files) && files[index] != "none" {
				args = append(args, "--"+name, filepath.Join(*testsDir, files[index]))
			}
		}
	}
	return args
}
