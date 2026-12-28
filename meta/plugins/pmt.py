from pathlib import Path

from cutekit import cli, model, shell

from . import html5lib_tests, wpt
from .reftests.reftest import TESTS_DIR, buildPaperMuncher

META_DIR = Path(__file__).parent.parent
PMT_DIR = META_DIR / "pmt"

# What "./ck pmt" runs when it is given no suite.
DEFAULT_SUITES = ["reftest", "html5lib-tokenizer", "html5lib-tree"]
ALL_SUITES = DEFAULT_SUITES + ["wpt"]


class PmtArgs(model.TargetArgs):
    pmtArgs: list[str] = cli.extra(
        "pmt-args",
        f"Flags and suites for pmt run, see pmt run -h (default suites: {', '.join(DEFAULT_SUITES)})",
    )


@cli.command("pmt", "Run the tests with pmt, the Go runner")
def _(args: PmtArgs) -> None:
    paperMuncher = buildPaperMuncher(args)
    html5lib_tests._ensureTests()
    html5libRunner = html5lib_tests._buildTestRunner(args)
    if "wpt" in args.pmtArgs:
        wpt._ensureWpts()
        if not (wpt.WPT_ROOT / "MANIFEST.json").exists():
            shell.exec("./wpt", "manifest", cwd=str(wpt.WPT_ROOT))
    paperMuncher.useEnv()

    suites = [] if any(arg in ALL_SUITES for arg in args.pmtArgs) else DEFAULT_SUITES
    shell.exec(
        "go", "run", ".", "run",
        "--paper-muncher", str(paperMuncher.path.resolve()),
        "--reftest-dir", str(TESTS_DIR.resolve()),
        "--html5lib-binary", str(html5libRunner.path.resolve()),
        "--html5lib-dir", str(html5lib_tests.HTML5LIB_TESTS_ROOT.resolve()),
        "--html5lib-xfail", str((META_DIR / "html5lib").resolve()),
        "--wpt-dir", str(wpt.WPT_ROOT.resolve()),
        "--wpt-include", str((META_DIR / "wpt" / "includelist").resolve()),
        "--wpt-golden", str((META_DIR / "wpt" / "golden").resolve()),
        "--wpt-plugin", str((META_DIR / "wpt" / "plugin").resolve()),
        *args.pmtArgs, *suites,
        cwd=str(PMT_DIR),
    )
