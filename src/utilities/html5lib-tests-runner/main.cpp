#include <karm/entry>

import Karm.Core;
import Karm.Cli;

import Html5LibTest;

using namespace Karm;
using namespace Karm::Literals;
using namespace Karm::Ref::Literals;

enum struct Suite {
    TOKENIZER,
    TREE_CONSTRUCTION,
    _LEN,
};

Async::Task<> entryPointAsync(Sys::Env& env, [[maybe_unused]] Async::CancellationToken ct) {
    auto suiteArg = Cli::option<Opt<Suite>>(Some('s'), "suite"s, "The type of test to run"s);
    auto inputsArg = Cli::operand<Vec<Str>>("inputs"s, "Input files, one test each (default: stdin)"s, Vec<Str>{"-"s});

    Cli::Command cmd{
        "html5lib-tests-runner"s,
        "Runner for the html5lib test suite format."s,
        {
            Cli::Section{
                "Runner Options"s,
                {suiteArg, inputsArg},
            },
        }
    };

    co_try$(cmd.exec(env));
    if (not cmd)
        co_return Ok();

    if (not suiteArg.value())
        co_return Error::invalidInput("test suite required");

    // Each input gets one line of output, so one process can run many tests.
    for (auto& inputArg : inputsArg.value()) {
        auto input =
            inputArg == "-"
                ? "fd:stdin"_url
                : Ref::parseUrlOrPath(inputArg, env.cwd());
        auto inputString = co_try$(Sys::readAllText<Utf8>(input));

        Html5LibTest::Result result;
        if (suiteArg.value() == Suite::TOKENIZER) {
            result = co_try$(Html5LibTest::Tokenizer::run(inputString));
        } else if (suiteArg.value() == Suite::TREE_CONSTRUCTION) {
            result = co_try$(Html5LibTest::TreeConstruction::run(inputString));
        } else {
            co_return Error::invalidInput("no suite provided expected tokenizer or tree-construction");
        }

        Serde::Object json = {
            {"reference"s, std::move(result.reference)},
            {"actual"s, std::move(result.actual)},
        };

        co_try$(Io::format(Sys::out(), "{}\n", co_try$(Json::unparse(json))));
    }

    co_return Ok();
}
