#include <karm/test>

import Karm.Diag;
import Karm.Ref;
import Vaev.Engine;

using namespace Karm;
using namespace Karm::Literals;
using namespace Karm::Ref::Literals;

namespace Vaev::Style::Tests {

static StyleSheet _parseSheet(Str css) {
    RegisteredPropertySet registry = defaultRegistry();
    Io::SScan s{css};
    auto diags = Diag::Collector::ignore();
    return StyleSheet::parse(registry, s, diags, ""_url);
}

static Res<String> _nestedSelector(Str css) {
    auto sheet = _parseSheet(Io::format(".a {{ {} {{ }} }}", css));
    if (sheet.rules.len() != 1)
        return Error::invalidData("expected one rule");
    auto parent = sheet.rules[0].is<StyleRule>();
    if (not parent or parent->rules.len() != 1)
        return Error::invalidData("expected one nested rule");
    auto nested = parent->rules[0].is<StyleRule>();
    if (not nested)
        return Error::invalidData("expected a nested style rule");
    return Ok(serialize(nested->selectors));
}

test$("vaev-style-nesting-relative-selectors") {
    assertEq$(try$(_nestedSelector(".b")), "& .b"s);
    assertEq$(try$(_nestedSelector("> .b")), "& > .b"s);
    assertEq$(try$(_nestedSelector("+ .b")), "& + .b"s);
    assertEq$(try$(_nestedSelector("~ .b")), "& ~ .b"s);
    assertEq$(try$(_nestedSelector("div")), "& div"s);
    assertEq$(try$(_nestedSelector("::before")), "& ::before"s);

    return Ok();
}

test$("vaev-style-nesting-absolute-selectors") {
    assertEq$(try$(_nestedSelector("&")), "&"s);
    assertEq$(try$(_nestedSelector("&.b")), "&.b"s);
    assertEq$(try$(_nestedSelector(".b &")), ".b &"s);
    assertEq$(try$(_nestedSelector("& > .b")), "& > .b"s);
    assertEq$(try$(_nestedSelector("&::before")), "&::before"s);
    assertEq$(try$(_nestedSelector(":is(&) .b")), ":is(&) .b"s);
    assertEq$(try$(_nestedSelector("> &")), "& > &"s);

    return Ok();
}

test$("vaev-style-nesting-selector-list") {
    assertEq$(try$(_nestedSelector("&.b, .c, > .d")), "&.b, & .c, & > .d"s);

    return Ok();
}

test$("vaev-style-nesting-invalid-rule") {
    auto sheet = _parseSheet(".a { color: red; .b:unknown { color: blue; } .c { color: green; } }");
    assertEq$(sheet.rules.len(), 1uz);

    auto parent = sheet.rules[0].is<StyleRule>();
    assert$(parent.has());
    assertEq$(parent->declarations.len(), 1uz);
    assertEq$(parent->rules.len(), 1uz);
    assertEq$(serialize(parent->rules[0].expect<StyleRule>().selectors), "& .c"s);

    return Ok();
}

test$("vaev-style-nesting-invalid-at-rule") {
    auto sheet = _parseSheet(".a { @font-face { font-family: foo; } @page { margin: 0; } }");
    assertEq$(sheet.rules.len(), 1uz);

    auto parent = sheet.rules[0].is<StyleRule>();
    assert$(parent.has());
    assertEq$(parent->rules.len(), 0uz);

    return Ok();
}

test$("vaev-style-nesting-mixed-declarations") {
    auto sheet = _parseSheet(".a { color: red; .b { color: blue; } color: green; display: block; .c { } }");
    assertEq$(sheet.rules.len(), 1uz);

    auto parent = sheet.rules[0].is<StyleRule>();
    assert$(parent.has());
    assertEq$(parent->declarations.len(), 1uz);
    assertEq$(parent->rules.len(), 3uz);

    auto b = parent->rules[0].is<StyleRule>();
    assert$(b.has());
    assert$(not b->isNestedDeclarations);

    auto decls = parent->rules[1].is<StyleRule>();
    assert$(decls.has());
    assert$(decls->isNestedDeclarations);
    assertEq$(decls->declarations.len(), 2uz);
    assertEq$(serialize(decls->selectors), ".a"s);

    auto c = parent->rules[2].is<StyleRule>();
    assert$(c.has());
    assert$(not c->isNestedDeclarations);

    return Ok();
}

test$("vaev-style-nesting-group-rules") {
    auto sheet = _parseSheet(".a::before { @media screen { color: red; & { color: blue; } } @supports (display: block) { } @layer l { color: green; } }");
    assertEq$(sheet.rules.len(), 1uz);

    auto parent = sheet.rules[0].is<StyleRule>();
    assert$(parent.has());
    assertEq$(parent->rules.len(), 3uz);

    auto media = parent->rules[0].is<MediaRule>();
    assert$(media.has());
    assertEq$(media->rules.len(), 2uz);

    auto decls = media->rules[0].is<StyleRule>();
    assert$(decls.has());
    assert$(decls->isNestedDeclarations);
    assertEq$(serialize(decls->selectors), ".a::before"s);

    auto nested = media->rules[1].is<StyleRule>();
    assert$(nested.has());
    assert$(not nested->isNestedDeclarations);
    assertEq$(serialize(nested->selectors), "&"s);

    assert$(parent->rules[1].is<SupportsRule>().has());

    auto layer = parent->rules[2].is<LayerBlockRule>();
    assert$(layer.has());
    assertEq$(layer->rules.len(), 1uz);

    return Ok();
}

test$("vaev-style-nesting-specificity") {
    auto sheet = _parseSheet(".a, #b { .c { } &.d { } }");
    auto const& parent = sheet.rules[0].expect<StyleRule>();

    auto const& c = parent.rules[0].expect<StyleRule>();
    assertEq$(specificity(c.selectors[0]), Specificity(1, 1, 0));

    auto const& d = parent.rules[1].expect<StyleRule>();
    assertEq$(specificity(d.selectors[0]), Specificity(1, 1, 0));

    return Ok();
}

test$("vaev-style-nesting-top-level") {
    auto sheet = _parseSheet("& { color: red; }");
    auto const& rule = sheet.rules[0].expect<StyleRule>();
    assertEq$(specificity(rule.selectors[0]), Specificity(0, 0, 0));

    return Ok();
}

} // namespace Vaev::Style::Tests
