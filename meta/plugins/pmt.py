from pathlib import Path

from cutekit import cli, const, model, shell

from . import html5lib_tests, wpt
from .reftests.reftest import TESTS_DIR, buildPaperMuncher

META_DIR = Path(__file__).parent.parent
PMT_DIR = META_DIR / "pmt"
REPORT_DIR = Path(const.PROJECT_CK_DIR) / "tests" / "pmt"

SUITES = ["reftest", "html5lib-tokenizer", "html5lib-tree", "wpt"]


class PmtArgs(model.TargetArgs):
    pmtArgs: list[str] = cli.extra(
        "pmt-args",
        "Flags and suites for pmt run, see pmt run -h (default: every suite, but only the golden tests of wpt)",
    )


@cli.command("pmt", "Run the tests with pmt, the Go runner")
def _(args: PmtArgs) -> None:
    paperMuncher = buildPaperMuncher(args)
    html5lib_tests._ensureTests()
    html5libRunner = html5lib_tests._buildTestRunner(args)
    suites = [] if any(arg in SUITES for arg in args.pmtArgs) else ["--wpt-golden-only", *SUITES]
    if "wpt" in args.pmtArgs + suites:
        wpt._ensureWpts()
        if not (wpt.WPT_ROOT / "MANIFEST.json").exists():
            shell.exec("./wpt", "manifest", cwd=str(wpt.WPT_ROOT))
    paperMuncher.useEnv()
    karmCore = model.Registry.use(args).lookup("karm-core", model.Component)

    shell.exec(
        "go", "run", ".", "run",
        "--report-dir", str(REPORT_DIR.resolve()),
        "--messages-dir", str((Path(karmCore.dirname()) / "base" / "defs").resolve()),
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
