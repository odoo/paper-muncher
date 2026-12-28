"""Lets wptrunner draw the reftests with paper-muncher."""
import base64
import subprocess

from wptrunner.browsers.base import ExecutorBrowser, NullBrowser, require_arg
from wptrunner.executors import executor_kwargs
from wptrunner.executors.base import RefTestExecutor, RefTestImplementation
from wptrunner.products import Product


class PaperMuncher(NullBrowser):
    def __init__(self, logger, binary, **kwargs):
        super().__init__(logger, **kwargs)
        self.binary = binary

    def executor_browser(self):
        return ExecutorBrowser, {"binary": self.binary}


class PaperMuncherRefTest(RefTestExecutor):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.implementation = RefTestImplementation(self)

    def reset(self):
        self.implementation.reset()

    def screenshot(self, test, viewport_size, dpi, page_ranges):
        try:
            ended = subprocess.run(
                [self.browser.binary, "--quiet", "--background", "transparent",
                 "--width", "800px", "--height", "600px",
                 "-f", "public.png", self.test_url(test)],
                capture_output=True, timeout=test.timeout * self.timeout_multiplier)
        except subprocess.TimeoutExpired:
            return False, ("TIMEOUT", None)
        if ended.returncode != 0:
            return False, ("CRASH", ended.stderr.decode(errors="replace")[:500])
        if not ended.stdout:
            return False, ("CRASH", "paper-muncher wrote no image")
        return True, [base64.b64encode(ended.stdout).decode()]

    def do_test(self, test):
        return self.convert_result(test, self.implementation.run_test(test))


def product():
    return Product(
        name="paper_muncher",
        browser_classes={None: PaperMuncher},
        executor_classes={"reftest": PaperMuncherRefTest},
        check_args=lambda **kwargs: require_arg(kwargs, "binary"),
        get_browser_kwargs=lambda logger, test_type, run_info_data, **kwargs: {"binary": kwargs["binary"]},
        get_executor_kwargs=lambda logger, *args, **kwargs: executor_kwargs(*args, **kwargs),
        env_options={},
        get_env_extras=lambda **kwargs: [],
        get_timeout_multiplier=lambda *args, **kwargs: 1,
    )
