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

static Res<> _expectSameUsed(Test::Driver& _driver, Str test, Str ref) {
    auto testColor = try$(Css::parseValue<Css::Color>(test));
    auto refColor = try$(Css::parseValue<Css::Color>(ref));
    assertEq$(toUsed(testColor, Gfx::BLACK), toUsed(refColor, Gfx::BLACK));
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
