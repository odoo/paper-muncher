package reftest

import (
	"encoding/xml"
	"fmt"
	"slices"
	"strings"
)

var supportedTestProps = []string{
	"name",
	"width",
	"height",
	"flow",
	"margins",
	"scale",
	"features",
	"skip",
	"xfail",
}

var supportedCaseProps = []string{
	"inputs",
	"header",
	"header-size",
	"footer",
	"footer-size",
	"help",
	"skip",
	"xfail",
}

const defaultContainer = `<html xmlns="http://www.w3.org/1999/xhtml"><body><slot/></body></html>`

type fileXML struct {
	XMLName xml.Name     `xml:"tests"`
	Attrs   []xml.Attr   `xml:",any,attr"`
	Blocks  []blockXML   `xml:"test"`
	Others  []elementXML `xml:",any"`
}

type blockXML struct {
	Attrs     []xml.Attr   `xml:",any,attr"`
	Container *elementXML  `xml:"container"`
	Children  []elementXML `xml:",any"`
}

type elementXML struct {
	XMLName xml.Name
	Attrs   []xml.Attr `xml:",any,attr"`
	Inner   string     `xml:",innerxml"`
}

type testBlock struct {
	id        string
	props     map[string]string
	reference testCase
	cases     []testCase
}

type testCase struct {
	id       string
	number   int
	tag      string
	props    map[string]string
	document string
}

func parse(file string, data []byte) ([]testBlock, error) {
	var root fileXML
	if err := xml.Unmarshal(data, &root); err != nil {
		return nil, fmt.Errorf("%s: %w", file, err)
	}
	if len(root.Others) > 0 {
		return nil, fmt.Errorf("%s: unknown element <%s> in <tests>", file, root.Others[0].XMLName.Local)
	}

	var namespaces string
	for _, attr := range root.Attrs {
		if attr.Name.Space == "xmlns" {
			namespaces += fmt.Sprintf(" xmlns:%s=%q", attr.Name.Local, attr.Value)
		}
	}

	var blocks []testBlock
	for blockIndex, block := range root.Blocks {
		parsed, err := parseBlock(block, file, namespaces)
		if err != nil {
			return nil, fmt.Errorf("%s: test %d: %w", file, blockIndex+1, err)
		}
		for _, other := range blocks {
			if other.id == parsed.id {
				return nil, fmt.Errorf("%s: two tests are named %q", file, parsed.props["name"])
			}
		}
		blocks = append(blocks, parsed)
	}

	return blocks, nil
}

func parseBlock(block blockXML, file, namespaces string) (testBlock, error) {
	blockProps, err := readProps(block.Attrs, supportedTestProps, "test")
	if err != nil {
		return testBlock{}, err
	}
	if blockProps["name"] == "" {
		return testBlock{}, fmt.Errorf("no name")
	}
	id := file + "#" + blockProps["name"]

	container := defaultContainer
	if block.Container != nil {
		container = block.Container.Inner
	}
	container = strings.Replace(container, "<html", "<html"+namespaces, 1)
	container = strings.Replace(container, "<slot />", "<slot/>", 1)
	beforeSlot, afterSlot, found := strings.Cut(container, "<slot/>")
	if !found {
		return testBlock{}, fmt.Errorf("container has no <slot/>")
	}

	var cases []testCase
	for _, child := range block.Children {
		tag := child.XMLName.Local
		if tag != "rendering" && tag != "error" {
			return testBlock{}, fmt.Errorf("unknown element <%s>", tag)
		}

		caseProps, err := readProps(child.Attrs, supportedCaseProps, tag)
		if err != nil {
			return testBlock{}, err
		}

		cases = append(cases, testCase{
			id:       fmt.Sprintf("%s.%d", id, len(cases)),
			number:   len(cases),
			tag:      tag,
			props:    caseProps,
			document: beforeSlot + child.Inner + afterSlot,
		})
	}
	if len(cases) == 0 {
		return testBlock{}, fmt.Errorf("no <rendering> or <error>")
	}

	return testBlock{id: id, props: blockProps, reference: cases[0], cases: cases[1:]}, nil
}

// readProps reads the attributes of an element, which must all be supported.
func readProps(attrs []xml.Attr, supported []string, element string) (map[string]string, error) {
	props := map[string]string{}
	for _, attr := range attrs {
		if !slices.Contains(supported, attr.Name.Local) {
			return nil, fmt.Errorf("unsupported attribute %q on <%s>", attr.Name.Local, element)
		}
		props[attr.Name.Local] = attr.Value
	}
	return props, nil
}
