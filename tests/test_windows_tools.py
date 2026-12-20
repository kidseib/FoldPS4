import importlib.util
from pathlib import Path
import unittest

TOOLS = Path(__file__).resolve().parents[1] / "tools"


def load(name, filename):
    spec = importlib.util.spec_from_file_location(name, TOOLS / filename)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


runner = load("test_shadps4_windows", "test-shadps4-windows.py")
GOOD_LOG = ("[Tty] <Info> (Game:Main) log_flush: [stdout] FOLDPS4_EMULATOR_SMOKE_PASS\n"
            "Exiting with status code 0\n")


class TestWindowsRunner(unittest.TestCase):
    def test_good_log(self):
        self.assertTrue(runner.validate_smoke_log(GOOD_LOG))

    def test_missing_pass_marker(self):
        with self.assertRaises(ValueError):
            runner.validate_smoke_log("Exiting with status code 0\n")

    def test_nonzero_guest_exit(self):
        with self.assertRaises(ValueError):
            runner.validate_smoke_log(GOOD_LOG.replace("code 0", "code 1"))

    def test_missing_exit_line(self):
        with self.assertRaises(ValueError):
            runner.validate_smoke_log("FOLDPS4_EMULATOR_SMOKE_PASS\n")


if __name__ == "__main__":
    unittest.main()
