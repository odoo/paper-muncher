package reftest

import (
	"reflect"
	"strings"
	"testing"
)

func TestParse(t *testing.T) {
	blocks, err := parse("x.xhtml", []byte(`<tests>
	<test name="box" width="100px">
		<rendering>A</rendering>
		<error help="different">B</error>
	</test>
	<test name="framed">
		<container><html><body><section><slot /></section></body></html></container>
		<rendering>C</rendering>
		<rendering>D</rendering>
	</test>
</tests>`))
	if err != nil {
		t.Fatal(err)
	}
	html := func(body string) string {
		return `<html xmlns="http://www.w3.org/1999/xhtml"><body>` + body + `</body></html>`
	}
	want := []testBlock{{
		id:        "x.xhtml#box",
		props:     map[string]string{"name": "box", "width": "100px"},
		reference: testCase{id: "x.xhtml#box.0", number: 0, tag: "rendering", props: map[string]string{}, document: html("A")},
		cases:     []testCase{{id: "x.xhtml#box.1", number: 1, tag: "error", props: map[string]string{"help": "different"}, document: html("B")}},
	}, {
		id:        "x.xhtml#framed",
		props:     map[string]string{"name": "framed"},
		reference: testCase{id: "x.xhtml#framed.0", number: 0, tag: "rendering", props: map[string]string{}, document: `<html><body><section>C</section></body></html>`},
		cases:     []testCase{{id: "x.xhtml#framed.1", number: 1, tag: "rendering", props: map[string]string{}, document: `<html><body><section>D</section></body></html>`}},
	}}
	if !reflect.DeepEqual(blocks, want) {
		t.Errorf("parse =\n%+v\nwant\n%+v", blocks, want)
	}
}

func TestParseNamespaces(t *testing.T) {
	blocks, err := parse("x.xhtml", []byte(`<tests xmlns:ex="http://www.example.org/">
	<test name="a"><rendering/><rendering><div ex:data-y="y"/></rendering></test>
</tests>`))
	if err != nil {
		t.Fatal(err)
	}
	document := blocks[0].cases[0].document
	want := `<html xmlns:ex="http://www.example.org/" xmlns=`
	if !strings.HasPrefix(document, want) {
		t.Errorf("document = %q, want it to start with %q", document, want)
	}
}

func TestParseErrors(t *testing.T) {
	for _, test := range []struct {
		name  string
		input string
		want  string
	}{
		{"bad xml", `<tests>`, "x.xhtml: XML syntax error"},
		{"wrong root", `<foo/>`, "expected element type <tests> but have <foo>"},
		{"unknown element in tests", `<tests><rendering/></tests>`, "unknown element <rendering> in <tests>"},
		{"unknown test attribute", `<tests><test name="a" widht="1px"><rendering/></test></tests>`, `test 1: unsupported attribute "widht" on <test>`},
		{"test attribute on a case", `<tests><test name="a"><rendering width="1px"/></test></tests>`, `test 1: unsupported attribute "width" on <rendering>`},
		{"unknown element in test", `<tests><test name="a"><div/></test></tests>`, "unknown element <div>"},
		{"no cases", `<tests><test name="a"/></tests>`, "no <rendering> or <error>"},
		{"no name", `<tests><test><rendering/></test></tests>`, "test 1: no name"},
		{"same name twice", `<tests><test name="a"><rendering/></test><test name="a"><rendering/></test></tests>`, `two tests are named "a"`},
		{"no slot", `<tests><test name="a"><container><html/></container><rendering/></test></tests>`, "no <slot/>"},
	} {
		t.Run(test.name, func(t *testing.T) {
			_, err := parse("x.xhtml", []byte(test.input))
			if err == nil || !strings.Contains(err.Error(), test.want) {
				t.Errorf("error = %v, want it to contain %q", err, test.want)
			}
		})
	}
}
