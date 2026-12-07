/* Ported from web-platform-tests @ ba6d9f67 */
/* https://github.com/web-platform-tests/wpt/tree/ba6d9f678ee91de9f58097921ed34e9b6b6849d3 */

/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * The 3-Clause BSD License
 *
 * Copyright © web-platform-tests contributors
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted
 * provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of
 *    conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of
 *    conditions and the following disclaimer in the documentation and/or other materials provided
 *    with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to
 *    endorse or promote products derived from this software without specific prior written
 *    permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
 * FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <karm/test>

import Vaev.Engine;
import Karm.Gfx;

using namespace Karm;

namespace Vaev::Style::Tests {

// NOTE: The computed value is an sRGB color, so both colors are compared once resolved.

// NOTE: The cases using sign(1em - 10px) or 2cqw are not ported, relative units in calc() can't be resolved without a
//       font or a container yet.

static Res<> _expectSameUsed(Test::Driver& _driver, Str test, Str ref, Str current = "black") {
    auto currentColor = toUsed(try$(Css::parseValue<Css::Color>(current)), Gfx::BLACK);
    auto testColor = try$(Css::parseValue<Css::Color>(test));
    auto refColor = try$(Css::parseValue<Css::Color>(ref));
    assertEq$(toUsed(testColor, currentColor), toUsed(refColor, currentColor));
    return Ok();
}

// https://github.com/web-platform-tests/wpt/blob/ba6d9f67/css/css-color/parsing/color-computed-relative-color.html
test$("vaev-style-wpt-css-css-color-parsing-color-computed-relative-color") {
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g b)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g b / alpha)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g b / alpha)", "color(srgb 0.2 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from hsl(120deg 20% 50% / .5) r g b / alpha)", "color(srgb 0.4 0.6 0.4 / 0.5)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(from rebeccapurple r g b) r g b)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 0 0 0)", "color(srgb 0 0 0)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 0 0 0 / 0)", "color(srgb 0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 0 g b / alpha)", "color(srgb 0 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r 0 b / alpha)", "color(srgb 0.4 0 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g 0 / alpha)", "color(srgb 0.4 0.2 0)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g b / 0)", "color(srgb 0.4 0.2 0.6 / 0)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) 0 g b / alpha)", "color(srgb 0 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r 0 b / alpha)", "color(srgb 0.2 0 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g 0 / alpha)", "color(srgb 0.2 0.4 0 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g b / 0)", "color(srgb 0.2 0.4 0.6 / 0)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 25 g b / alpha)", "color(srgb 0.098 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r 25 b / alpha)", "color(srgb 0.4 0.098 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g 25 / alpha)", "color(srgb 0.4 0.2 0.098)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g b / .25)", "color(srgb 0.4 0.2 0.6 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) 25 g b / alpha)", "color(srgb 0.098 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r 25 b / alpha)", "color(srgb 0.2 0.098 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g 25 / alpha)", "color(srgb 0.2 0.4 0.098 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g b / .20)", "color(srgb 0.2 0.4 0.6 / 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 20% g b / alpha)", "color(srgb 0.2 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r 20% b / alpha)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g 20% / alpha)", "color(srgb 0.4 0.2 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g b / 20%)", "color(srgb 0.4 0.2 0.6 / 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) 20% g b / alpha)", "color(srgb 0.2 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r 20% b / alpha)", "color(srgb 0.2 0.2 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g 20% / alpha)", "color(srgb 0.2 0.4 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g b / 20%)", "color(srgb 0.2 0.4 0.6 / 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 25 g b / 25%)", "color(srgb 0.098 0.2 0.6 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r 25 b / 25%)", "color(srgb 0.4 0.098 0.6 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g 25 / 25%)", "color(srgb 0.4 0.2 0.098 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) 25 g b / 25%)", "color(srgb 0.098 0.4 0.6 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r 25 b / 25%)", "color(srgb 0.2 0.098 0.6 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r g 25 / 25%)", "color(srgb 0.2 0.4 0.098 / 0.25)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple g b r)", "color(srgb 0.2 0.6 0.4)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple b alpha r / g)", "color(srgb 0.6 0.00392156862745098 0.4)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r r r / r)", "color(srgb 0.4 0.4 0.4)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple alpha alpha alpha / alpha)", "color(srgb 0.00392156862745098 0.00392156862745098 0.00392156862745098)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) g b r)", "color(srgb 0.4 0.6 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) b alpha r / g)", "color(srgb 0.6 0.0031372549019607846 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r r r / r)", "color(srgb 0.2 0.2 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) alpha alpha alpha / alpha)", "color(srgb 0.0031372549019607846 0.0031372549019607846 0.0031372549019607846 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r 20% 10)", "color(srgb 0.4 0.2 0.0392)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r 10 20%)", "color(srgb 0.4 0.0392 0.2)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple 0% 10 10)", "color(srgb 0 0.0392 0.0392)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r 20% 10)", "color(srgb 0.2 0.2 0.0392 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) r 10 20%)", "color(srgb 0.2 0.0392 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) 0% 10 10)", "color(srgb 0 0.0392 0.0392 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple calc(r) calc(g) calc(b))", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r calc(g * 2) 10)", "color(srgb 0.4 0.4 0.0392)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple b calc(r * .5) 10)", "color(srgb 0.6 0.2 0.0392)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r calc(g * .5 + g * .5) 10)", "color(srgb 0.4 0.2 0.0392)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r calc(b * .5 - g * .5) 10)", "color(srgb 0.4 0.2 0.0392)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20%, 40%, 60%, 80%) calc(r) calc(g) calc(b) / calc(alpha))", "color(srgb 0.2 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(100 110 120 / 0.8) calc(r + 1) calc(g + 1) calc(b + 1) / calc(alpha + 0.01))", "color(srgb 0.396 0.435 0.475 / 0.81)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple calc((r / 255) * 100%) calc((g / 255) * 100%) calc((b / 255) * 100%) / calc(alpha * 100%))", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(from rebeccapurple r g b / calc(alpha + 0.5)) r g b / calc(alpha - 0.5))", "color(srgb 0.4 0.2 0.6 / 0.5)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(from rebeccapurple r g b / calc(alpha - 1.5)) r g b / calc(alpha + 0.5))", "color(srgb 0.4 0.2 0.6 / 0.5)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple none none none)", "color(srgb none none none)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple none none none / none)", "color(srgb none none none / none)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g none)", "color(srgb 0.4 0.2 none)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g none / alpha)", "color(srgb 0.4 0.2 none)"));
    try$(_expectSameUsed(_driver, "rgb(from rebeccapurple r g b / none)", "color(srgb 0.4 0.2 0.6 / none)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20% 40% 60% / 80%) r g none / alpha)", "color(srgb 0.2 0.4 none / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20% 40% 60% / 80%) r g b / none)", "color(srgb 0.2 0.4 0.6 / none)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(none none none) r g b)", "color(srgb none none none)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(none none none / none) r g b / alpha)", "color(srgb none none none / none)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20% none 60%) r g b)", "color(srgb 0.2 none 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(20% 40% 60% / none) r g b / alpha)", "color(srgb 0.2 0.4 0.6 / none)"));
    try$(_expectSameUsed(_driver, "rgb(from currentColor r g b)", "color(srgb 0.4 0.2 0.6)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "rgb(from color-mix(in srgb, red, red) r g b / alpha)", "color(srgb 1 0 0)"));
    try$(_expectSameUsed(_driver, "rgb(from rgb(from currentColor r g b) r g b)", "color(srgb 0.4 0.2 0.6)", "rebeccapurple"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s l)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s l / alpha)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h s l / alpha)", "color(srgb 0.2 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(120deg 20% 50% / .5) h s l / alpha)", "color(srgb 0.4 0.6 0.4 / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(from rebeccapurple h s l) h s l)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 0 0% 0%)", "color(srgb 0 0 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 0deg 0% 0%)", "color(srgb 0 0 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 0 0% 0% / 0)", "color(srgb 0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 0deg 0% 0% / 0)", "color(srgb 0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 0 s l / alpha)", "color(srgb 0.6 0.2 0.2)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 0deg s l / alpha)", "color(srgb 0.6 0.2 0.2)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h 0% l / alpha)", "color(srgb 0.4 0.4 0.4)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s 0% / alpha)", "color(srgb 0 0 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s l / 0)", "color(srgb 0.4 0.2 0.6 / 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) 0 s l / alpha)", "color(srgb 0.6 0.2 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) 0deg s l / alpha)", "color(srgb 0.6 0.2 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h 0% l / alpha)", "color(srgb 0.4 0.4 0.4 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h s 0% / alpha)", "color(srgb 0 0 0 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h s l / 0)", "color(srgb 0.2 0.4 0.6 / 0)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 25 s l / alpha)", "color(srgb 0.6 0.3667 0.2)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple 25deg s l / alpha)", "color(srgb 0.6 0.3667 0.2)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h 20% l / alpha)", "color(srgb 0.4 0.32 0.48)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s 20% / alpha)", "color(srgb 0.2 0.1 0.3)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s l / .25)", "color(srgb 0.4 0.2 0.6 / 0.25)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) 25 s l / alpha)", "color(srgb 0.6 0.3667 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) 25deg s l / alpha)", "color(srgb 0.6 0.3667 0.2 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h 20% l / alpha)", "color(srgb 0.32 0.4 0.48 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h s 20% / alpha)", "color(srgb 0.1 0.2 0.3 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h s l / .2)", "color(srgb 0.2 0.4 0.6 / 0.2)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h alpha l / s)", "color(srgb 0.4 0.396 0.404)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h l l / l)", "color(srgb 0.4 0.24 0.56)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h alpha alpha / alpha)", "color(srgb 0.01 0.01 0.01)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h alpha l / s)", "color(srgb 0.397 0.4 0.403)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h l l / l)", "color(srgb 0.24 0.4 0.56)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple calc(h) calc(s) calc(l))", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) calc(h) calc(s) calc(l) / calc(alpha))", "color(srgb 0.2 0.4 0.6 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(20 30 40 / 0.8) calc(h + 1) calc(s + 1) calc(l + 1) / calc(alpha + 0.01))", "color(srgb 0.537 0.372 0.283 / 0.81)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple calc((h / 360) * 360deg) calc((s / 100) * 100%) calc((l / 100) * 100%) / calc(alpha * 100%))", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s calc(50% * l / 100))", "color(srgb 0.2 0.1 0.3)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(l) + 1) * 50))", "color(srgb 0.553 0.492 0.184)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(asin(sin(l))) + 1) * 50))", "color(srgb 0.553 0.492 0.184)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(clamp(0, l, 50)) + 1) * 50))", "color(srgb 0.553 0.492 0.184)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(l * 1) + 1) * 50))", "color(srgb 0.553 0.492 0.184)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(l * (50rad / 50)) + 1) * 50))", "color(srgb 0.553 0.492 0.184)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(l * (50rad / (50deg * (180 / pi)))) + 1) * 50))", "color(srgb 0.553 0.492 0.184)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(from rebeccapurple h s l / calc(alpha + 0.5)) h s l / calc(alpha - 0.5))", "color(srgb 0.4 0.2 0.6 / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(from rebeccapurple h s l / calc(alpha - 1.5)) h s l / calc(alpha + 0.5))", "color(srgb 0.4 0.2 0.6 / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple none none none)", "hsl(none none none)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple none none none / none)", "hsl(none none none / none)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s none)", "hsl(270 50% none)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s none / alpha)", "hsl(270 50% none)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h s l / none)", "hsl(270 50% 40% / none)"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple none s l / alpha)", "hsl(none 50% 40%)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(120deg 20% 50% / .5) h s none / alpha)", "hsl(120 20% none / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(120deg 20% 50% / .5) h s l / none)", "hsl(120 20% 50% / none)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(120deg 20% 50% / .5) none s l / alpha)", "hsl(none 20% 50% / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(none none none) h s l)", "hsl(none none none)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(none none none / none) h s l / alpha)", "hsl(none none none / none)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(120deg none 50% / .5) h s l)", "hsl(120 none 50% / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(120deg 20% 50% / none) h s l / alpha)", "hsl(120 20% 50% / none)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(none 20% 50% / .5) h s l / alpha)", "hsl(none 20% 50% / 0.5)"));
    try$(_expectSameUsed(_driver, "hsl(from currentColor h s l)", "color(srgb 0.4 0.2 0.6)", "color(srgb 0.4 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from currentColor calc((h / 360) * 360deg) s l)", "color(srgb 0.2 0.2 0.6)", "color(srgb 0.2 0.2 0.6)"));
    try$(_expectSameUsed(_driver, "hsl(from color-mix(in srgb, red, red) h s l / alpha)", "color(srgb 1 0 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c h)", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c h / alpha)", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c h / alpha)", "oklch(0.7 0.45 30 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(2 3 400 / 500%) l c h / alpha)", "oklch(1 3 40)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(-2 -3 -400 / -500%) l c h / alpha)", "oklch(0 0 320 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(from oklch(0.7 0.45 30) l c h) l c h)", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from color(display-p3 0 0 0) l c h / alpha)", "oklch(0 0 none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) 0 0 0)", "oklch(0 0 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) 0 0 0deg)", "oklch(0 0 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) 0 0 0 / 0)", "oklch(0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) 0 0 0deg / 0)", "oklch(0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) 0 c h / alpha)", "oklch(0 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c h / 0)", "oklch(0.7 0.45 30 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) 0 c h / alpha)", "oklch(0 0.45 30 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c h / 0)", "oklch(0.7 0.45 30 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) 0.25 c h / alpha)", "oklch(0.25 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c h / .25)", "oklch(0.7 0.45 30 / 0.25)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) 0.25 c h / alpha)", "oklch(0.25 0.45 30 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c h / .25)", "oklch(0.7 0.45 30 / 0.25)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) 2 3 400 / 500)", "oklch(1 3 40)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) -2 -3 -400 / -500)", "oklch(0 0 320 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) 0.5 1.2 400deg / 500)", "oklch(0.5 1.2 40)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) 0.5 1.2 -400deg / -500)", "oklch(0.5 1.2 320 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) calc(l) calc(c) calc(h))", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) calc(l) calc(c) calc(h) / calc(alpha))", "oklch(0.7 0.45 30 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) calc(l * 100%) calc((c / 0.4) * 100%) calc((h / 360) * 360deg) / calc(alpha * 100%))", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(from oklch(0.7 0.45 30) l c h / calc(alpha + 0.5)) l c h / calc(alpha - 0.5))", "oklch(0.7 0.45 30 / 0.5)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(from oklch(0.7 0.45 30) l c h / calc(alpha - 1.5)) l c h / calc(alpha + 0.5))", "oklch(0.7 0.45 30 / 0.5)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 180deg)", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 .5turn)", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 calc(pi * 1rad))", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 200grad)", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 calc(120deg + 60deg))", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 calc(90deg + (pi * 0.5rad)))", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 calc(0.25turn + 100grad))", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 calc(180deg))", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from blue .5 .3 calc(0.2turn + 0.3turn))", "oklch(0.5 0.3 180)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) none none none)", "oklch(none none none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) none none none / none)", "oklch(none none none / none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c h / none)", "oklch(0.7 0.45 30 / none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c h / none)", "oklch(0.7 0.45 30 / none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(none none none) l c h)", "oklch(0 0 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(none none none / none) l c h / alpha)", "oklch(0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 none 30) l c h)", "oklch(0.7 0 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / none) l c h / alpha)", "oklch(0.7 0.45 30 / 0)"));
    try$(_expectSameUsed(_driver, "oklch(from currentColor l c h)", "oklch(0.7 0.45 30)", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "oklch(from color-mix(in oklch, oklch(0.7 0.45 30), oklch(0.7 0.45 30)) l c h / alpha)", "oklch(0.7 0.45 30)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g b)", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g b / alpha)", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g b)", "color(srgb 0.7 0.5 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g b / alpha)", "color(srgb 0.7 0.5 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(from color(srgb 0.7 0.5 0.3) srgb r g b) srgb r g b)", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 0 0 0)", "color(srgb 0 0 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 0 0 0 / 0)", "color(srgb 0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 0 g b / alpha)", "color(srgb 0 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r 0 b / alpha)", "color(srgb 0.7 0 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g 0 / alpha)", "color(srgb 0.7 0.5 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g b / 0)", "color(srgb 0.7 0.5 0.3 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb 0 g b / alpha)", "color(srgb 0 0.5 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r 0 b / alpha)", "color(srgb 0.7 0 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g 0 / alpha)", "color(srgb 0.7 0.5 0 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g b / 0)", "color(srgb 0.7 0.5 0.3 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 0.2 g b / alpha)", "color(srgb 0.2 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 20% g b / alpha)", "color(srgb 0.2 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r 0.2 b / alpha)", "color(srgb 0.7 0.2 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r 20% b / alpha)", "color(srgb 0.7 0.2 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g 0.2 / alpha)", "color(srgb 0.7 0.5 0.2)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g 20% / alpha)", "color(srgb 0.7 0.5 0.2)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g b / 0.2)", "color(srgb 0.7 0.5 0.3 / 0.2)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g b / 20%)", "color(srgb 0.7 0.5 0.3 / 0.2)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb 0.2 g b / alpha)", "color(srgb 0.2 0.5 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb 20% g b / alpha)", "color(srgb 0.2 0.5 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r 0.2 b / alpha)", "color(srgb 0.7 0.2 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r 20% b / alpha)", "color(srgb 0.7 0.2 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g 0.2 / alpha)", "color(srgb 0.7 0.5 0.2 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g 20% / alpha)", "color(srgb 0.7 0.5 0.2 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g b / 0.2)", "color(srgb 0.7 0.5 0.3 / 0.2)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g b / 20%)", "color(srgb 0.7 0.5 0.3 / 0.2)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 2 3 4)", "color(srgb 2 3 4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 2 3 4 / 5)", "color(srgb 2 3 4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb -2 -3 -4)", "color(srgb -2 -3 -4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb -2 -3 -4 / -5)", "color(srgb -2 -3 -4 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 200% 300% 400%)", "color(srgb 2 3 4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb 200% 300% 400% / 500%)", "color(srgb 2 3 4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb -200% -300% -400%)", "color(srgb -2 -3 -4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb -200% -300% -400% / -500%)", "color(srgb -2 -3 -4 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb g b r)", "color(srgb 0.5 0.3 0.7)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb b alpha r / g)", "color(srgb 0.3 1 0.7 / 0.5)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r r r / r)", "color(srgb 0.7 0.7 0.7 / 0.7)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb alpha alpha alpha / alpha)", "color(srgb 1 1 1)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb g b r)", "color(srgb 0.5 0.3 0.7 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb b alpha r / g)", "color(srgb 0.3 0.4 0.7 / 0.5)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r r r / r)", "color(srgb 0.7 0.7 0.7 / 0.7)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb alpha alpha alpha / alpha)", "color(srgb 0.4 0.4 0.4 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 1.7 1.5 1.3) srgb r g b)", "color(srgb 1.7 1.5 1.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 1.7 1.5 1.3) srgb r g b / alpha)", "color(srgb 1.7 1.5 1.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 1.7 1.5 1.3 / 140%) srgb r g b)", "color(srgb 1.7 1.5 1.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 1.7 1.5 1.3 / 140%) srgb r g b / alpha)", "color(srgb 1.7 1.5 1.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb -0.7 -0.5 -0.3) srgb r g b)", "color(srgb -0.7 -0.5 -0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb -0.7 -0.5 -0.3) srgb r g b / alpha)", "color(srgb -0.7 -0.5 -0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb -0.7 -0.5 -0.3 / -40%) srgb r g b)", "color(srgb -0.7 -0.5 -0.3 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb -0.7 -0.5 -0.3 / -40%) srgb r g b / alpha)", "color(srgb -0.7 -0.5 -0.3 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb calc(r) calc(g) calc(b))", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb calc(r) calc(g) calc(b) / calc(alpha))", "color(srgb 0.7 0.5 0.3 / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb calc(r * 100%) calc(g * 100%) calc(b * 100%) / calc(alpha * 100%))", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(from color(srgb 0.7 0.5 0.3) srgb r g b / calc(alpha + 0.5)) srgb r g b / calc(alpha - 0.5))", "color(srgb 0.7 0.5 0.3 / 0.5)"));
    try$(_expectSameUsed(_driver, "color(from color(from color(srgb 0.7 0.5 0.3) srgb r g b / calc(alpha - 1.5)) srgb r g b / calc(alpha + 0.5))", "color(srgb 0.7 0.5 0.3 / 0.5)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb none none none)", "color(srgb none none none)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb none none none / none)", "color(srgb none none none / none)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g none)", "color(srgb 0.7 0.5 none)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g none / alpha)", "color(srgb 0.7 0.5 none)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3) srgb r g b / none)", "color(srgb 0.7 0.5 0.3 / none)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g none / alpha)", "color(srgb 0.7 0.5 none / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 40%) srgb r g b / none)", "color(srgb 0.7 0.5 0.3 / none)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb none none none) srgb r g b)", "color(srgb 0 0 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb none none none / none) srgb r g b / alpha)", "color(srgb 0 0 0 / 0)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 none 0.3) srgb r g b)", "color(srgb 0.7 0 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / none) srgb r g b / alpha)", "color(srgb 0.7 0.5 0.3 / 0)"));
    try$(_expectSameUsed(_driver, "color(from currentColor srgb r g b)", "color(srgb 0.7 0.5 0.3)", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "color(from color-mix(in xyz, color(srgb 0.7 0.5 0.3), color(srgb 0.7 0.5 0.3)) srgb r g b / alpha)", "color(srgb 0.7 0.5 0.3)"));
    try$(_expectSameUsed(_driver, "oklch(from color(srgb 0.25 0.5 0.75) l c h)", "oklch(0.58555 0.118266 250.532)"));
    try$(_expectSameUsed(_driver, "color(from oklch(72.322% 0.12403 247.996) srgb r g b)", "color(srgb 0.382741 0.672675 0.938768)"));
    try$(_expectSameUsed(_driver, "rgb(from indianred 255 g b)", "color(srgb 1 0.36 0.36)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(200 50 50) h s calc(l + sin(3) * 100))", "color(srgb 0.46168 0.700933 0.82056)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(200 50 50) h s calc(sin(pi / 4) * 100))", "color(srgb 0.56066 0.755922 0.853553)"));
    try$(_expectSameUsed(_driver, "oklch(from green pow(l, 1) c h)", "oklch(0.519752 0.176858 142.4953)"));
    return Ok();
}

test$("vaev-style-wpt-css-css-color-parsing-color-computed-relative-color-xfail", XFAIL) {
    try$(_expectSameUsed(_driver, "rgb(from color-mix(in srgb, currentColor, red) r g b / alpha)", "color(srgb 0.7 0.1 0.3)", "rebeccapurple"));
    try$(_expectSameUsed(_driver, "hsl(from rebeccapurple h l s)", "color(srgb 0.5 0.3 0.7)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h l s)", "color(srgb 0.3 0.5 0.7 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from rgb(20%, 40%, 60%, 80%) h alpha alpha / alpha)", "color(srgb 0.01 0.01 0.01 / 0.8)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(50 50 50) h s calc((sin(sin(l)) + 1) * 50))", "color(srgb 0.555 0.494 0.185)"));
    try$(_expectSameUsed(_driver, "oklch(from oklab(0.7 45 30) l c h / alpha)", "oklch(0.7 54.08327 33.690068)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l 0 h / alpha)", "oklch(0.7 0 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c 0 / alpha)", "oklch(0.7 0.45 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c 0deg / alpha)", "oklch(0.7 0.45 0)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l 0 h / alpha)", "oklch(0.7 0 30 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c 0 / alpha)", "oklch(0.7 0.45 0 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c 0deg / alpha)", "oklch(0.7 0.45 0 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l 0.25 h / alpha)", "oklch(0.7 0.25 30)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c 25 / alpha)", "oklch(0.7 0.45 25)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c 25deg / alpha)", "oklch(0.7 0.45 25)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l 0.25 h / alpha)", "oklch(0.7 0.25 30 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c 25 / alpha)", "oklch(0.7 0.45 25 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c 25deg / alpha)", "oklch(0.7 0.45 25 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(.7 0.45 30) l c c / alpha)", "oklch(0.7 0.45 0.45)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(.7 0.45 30 / 40%) l c c / alpha)", "oklch(0.7 0.45 0.45 / 0.4)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.5 .05 0.1 / 0.8) calc(l + 0.01) calc(c + 0.01) calc(h + 0.01) / calc(alpha + 0.01))", "oklch(0.51 0.06 0.11 / 0.81)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c none)", "oklch(0.7 0.45 none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30) l c none / alpha)", "oklch(0.7 0.45 none)"));
    try$(_expectSameUsed(_driver, "oklch(from oklch(0.7 0.45 30 / 40%) l c none / alpha)", "oklch(0.7 0.45 none / 0.4)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb 0.7 0.5 0.3 / 0.8) srgb calc(r + 0.01) calc(g + 0.01) calc(b + 0.01) / calc(alpha + 0.01))", "color(srgb 0.71 0.51 0.31 / 0.81)"));
    try$(_expectSameUsed(_driver, "color(from color(srgb-linear 0.25 0.5 0.75) srgb r g b)", "color(srgb 0.537099 0.735357 0.880825)"));
    try$(_expectSameUsed(_driver, "color(from color(display-p3 0.25 0.5 0.75) srgb r g b)", "color(srgb 0.124076 0.507346 0.771127)"));
    try$(_expectSameUsed(_driver, "color(from color(a98-rgb 0.25 0.5 0.75) srgb r g b)", "color(srgb -0.153577 0.503993 0.764016)"));
    try$(_expectSameUsed(_driver, "color(from color(prophoto-rgb 0.25 0.5 0.75) srgb r g b)", "color(srgb -0.510562 0.61232 0.825249)"));
    try$(_expectSameUsed(_driver, "color(from color(rec2020 0.25 0.5 0.75) srgb r g b)", "color(srgb -0.328686 0.491201 0.76185)"));
    try$(_expectSameUsed(_driver, "color(from color(xyz-d50 0.25 0.5 0.75) srgb r g b)", "color(srgb -0.660025 0.874825 0.981099)"));
    try$(_expectSameUsed(_driver, "color(from color(xyz-d65 0.25 0.5 0.75) srgb r g b)", "color(srgb -0.611728 0.868673 0.856817)"));
    try$(_expectSameUsed(_driver, "color(from lab(67.5345 -8.6911 -41.6019) srgb r g b)", "color(srgb 0.382862 0.672716 0.938469)"));
    try$(_expectSameUsed(_driver, "color(from oklab(72.322% -0.0465 -0.1150) srgb r g b)", "color(srgb 0.382612 0.672697 0.938782)"));
    try$(_expectSameUsed(_driver, "color(from lch(67.5345% 42.5 258.2) srgb r g b)", "color(srgb 0.382863 0.672716 0.938469)"));
    try$(_expectSameUsed(_driver, "rgb(from var(--bg-color) r g b / 80%)", "color(srgb 0 0 1 / 0.8)"));
    try$(_expectSameUsed(_driver, "rgb(from var(--color) calc(r * .3 + g * .59 + b * .11) calc(r * .3 + g * .59 + b * .11) calc(r * .3 + g * .59 + b * .11))", "color(srgb 0.3 0.3 0.3)"));
    try$(_expectSameUsed(_driver, "hsl(from var(--accent) calc(h + 180) s l)", "color(srgb 0.7 0.13 0.16)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(200 50 50) h s calc((sin(50) + 2) * 20))", "color(srgb 0.173763 0.405446 0.521288)"));
    try$(_expectSameUsed(_driver, "hsl(from hsl(200 50 50) h s calc((sin(l) + 2) * 20))", "color(srgb 0.173763 0.405446 0.521288)"));
    try$(_expectSameUsed(_driver, "hsl(from currentColor h s calc((sin(l) + 2) * 20))", "color(srgb 0.173763 0.405446 0.521288)", "hsl(200 50 50)"));
    return Ok();
}

// https://github.com/web-platform-tests/wpt/blob/ba6d9f67/css/css-color/parsing/color-computed-color-function.html
test$("vaev-style-wpt-css-css-color-parsing-color-computed-color-function") {
    try$(_expectSameUsed(_driver, "color(srgb calc(50% * 3) calc(-150% / 3) calc(50%) / calc(-50% * 3))", "color(srgb 1.5 -0.5 0.5 / 0)"));
    return Ok();
}

// https://github.com/web-platform-tests/wpt/blob/ba6d9f67/css/css-color/parsing/color-computed-rgb.html
test$("vaev-style-wpt-css-css-color-parsing-color-computed-rgb") {
    try$(_expectSameUsed(_driver, "rgb(none none none)", "color(srgb none none none)"));
    try$(_expectSameUsed(_driver, "rgb(none none none / none)", "color(srgb none none none / none)"));
    try$(_expectSameUsed(_driver, "rgb(128 none none)", "color(srgb 0.50196078 none none)"));
    try$(_expectSameUsed(_driver, "rgb(128 none none / none)", "color(srgb 0.50196078 none none / none)"));
    try$(_expectSameUsed(_driver, "rgb(none none none / .5)", "color(srgb none none none / 0.5)"));
    try$(_expectSameUsed(_driver, "rgb(20% none none)", "color(srgb 0.2 none none)"));
    try$(_expectSameUsed(_driver, "rgb(20% none none / none)", "color(srgb 0.2 none none / none)"));
    try$(_expectSameUsed(_driver, "rgb(none none none / 50%)", "color(srgb none none none / 0.5)"));
    try$(_expectSameUsed(_driver, "rgba(none none none)", "color(srgb none none none)"));
    try$(_expectSameUsed(_driver, "rgba(none none none / none)", "color(srgb none none none / none)"));
    try$(_expectSameUsed(_driver, "rgba(128 none none)", "color(srgb 0.50196078 none none)"));
    try$(_expectSameUsed(_driver, "rgba(128 none none / none)", "color(srgb 0.50196078 none none / none)"));
    try$(_expectSameUsed(_driver, "rgba(none none none / .5)", "color(srgb none none none / 0.5)"));
    try$(_expectSameUsed(_driver, "rgba(20% none none)", "color(srgb 0.2 none none)"));
    try$(_expectSameUsed(_driver, "rgba(20% none none / none)", "color(srgb 0.2 none none / none)"));
    try$(_expectSameUsed(_driver, "rgba(none none none / 50%)", "color(srgb none none none / 0.5)"));
    try$(_expectSameUsed(_driver, "rgb(00, 51, 102)", "rgb(0, 51, 102)"));
    try$(_expectSameUsed(_driver, "RGB(153, 204, 255)", "rgb(153, 204, 255)"));
    try$(_expectSameUsed(_driver, "rgB(0, 0, 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgB(0, 51, 255)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgb(0,51,255)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgb(0\t,  51 ,255)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgb(/* R */0, /* G */51, /* B */255)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgb(42%, 3%, 50%)", "rgb(107, 8, 128)"));
    try$(_expectSameUsed(_driver, "RGB(100%, 100%, 100%)", "rgb(255, 255, 255)"));
    try$(_expectSameUsed(_driver, "rgB(0%, 0%, 0%)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgB(10%, 20%, 30%)", "rgb(26, 51, 77)"));
    try$(_expectSameUsed(_driver, "rgb(10%,20%,30%)", "rgb(26, 51, 77)"));
    try$(_expectSameUsed(_driver, "rgb(10%\t,  20% ,30%)", "rgb(26, 51, 77)"));
    try$(_expectSameUsed(_driver, "rgb(/* R */ 10%, /* G */ 20%, /* B */ 30%)", "rgb(26, 51, 77)"));
    try$(_expectSameUsed(_driver, "rgb(0, 0, 0, 0)", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0%, 0%, 0%, 0%)", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0%, 0%, 0%, 0)", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0, 0, 0, 0)", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(204, 0, 102, 0.3)", "rgba(204, 0, 102, 0.3)"));
    try$(_expectSameUsed(_driver, "RGBA(255, 255, 255, 0)", "rgba(255, 255, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgBA(0, 51, 255, 1)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0, 51, 255, 0.42)", "rgba(0, 51, 255, 0.42)"));
    try$(_expectSameUsed(_driver, "rgba(0, 51, 255, 0)", "rgba(0, 51, 255, 0)"));
    try$(_expectSameUsed(_driver, "RGBA(100%, 100%, 100%, 0)", "rgba(255, 255, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgba(42%, 3%, 50%, 0.3)", "rgba(107, 8, 128, 0.3)"));
    try$(_expectSameUsed(_driver, "rgBA(0%, 20%, 100%, 1)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 20%, 100%, 0.42)", "rgba(0, 51, 255, 0.42)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 20%, 100%, 0)", "rgba(0, 51, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgba(255, 255, 255, 0%)", "rgba(255, 255, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 0%, 0%, 0%)", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 0%, 0%)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0, 0, 0)", "rgb(0, 0, 0)"));
    return Ok();
}

test$("vaev-style-wpt-css-css-color-parsing-color-computed-rgb-xfail", XFAIL) {
    try$(_expectSameUsed(_driver, "rgb(2.5, 3.4, 4.6)", "rgb(3, 3, 5)"));
    try$(_expectSameUsed(_driver, "r\\gb(00, 51, 102)", "rgb(0, 51, 102)"));
    try$(_expectSameUsed(_driver, "r\\67 b(00, 51, 102)", "rgb(0, 51, 102)"));
    try$(_expectSameUsed(_driver, "rgb(-51, 306, 0)", "rgb(0, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgb(-12%, 110%, 1400%)", "rgb(0, 255, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0, 51, 255, 1.1)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0, 51, 255, 37)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0, 51, 255, -0.1)", "rgba(0, 51, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0, 51, 255, -139)", "rgba(0, 51, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 20%, 100%, 1.1)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 20%, 100%, 37)", "rgb(0, 51, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 20%, 100%, -0.1)", "rgba(0, 51, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0%, 20%, 100%, -139)", "rgba(0, 51, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgb(calc(infinity), 0, 0)", "rgb(255, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, calc(infinity), 0)", "rgb(0, 255, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, 0, calc(infinity))", "rgb(0, 0, 255)"));
    try$(_expectSameUsed(_driver, "rgba(0, 0, 0, calc(infinity))", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(calc(-infinity), 0, 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, calc(-infinity), 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, 0, calc(-infinity))", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0, 0, 0, calc(-infinity))", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(calc(NaN), 0, 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, calc(NaN), 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, 0, calc(NaN))", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0, 0, 0, calc(NaN))", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(calc(0 / 0), 0, 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, calc(0 / 0), 0)", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(0, 0, calc(0 / 0))", "rgb(0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgba(0, 0, 0, calc(0 / 0))", "rgba(0, 0, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(var(--high), 0, 0)", "rgb(255, 0, 0)"));
    try$(_expectSameUsed(_driver, "rgb(var(--negative), 64, 128)", "rgb(0, 64, 128)"));
    return Ok();
}

} // namespace Vaev::Style::Tests
