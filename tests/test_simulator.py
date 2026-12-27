"""Regression tests for the actual compiled simulator."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class SimulatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.work.cleanup)
        cls.exe = Path(cls.work.name) / "sim"
        subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
                        str(ROOT / "tools/debounce_sim.c"),
                        str(ROOT / "experiments/button-debounce/debounce.c"),
                        "-o", str(cls.exe)], check=True)

    def run_sim(self, data, *args):
        return subprocess.run([str(self.exe), *args], input=data, capture_output=True,
                              timeout=3)

    def test_tokens_must_be_separated(self):
        result = self.run_sim(b"0" * 63 + b"1\n")
        self.assertEqual(result.returncode, 2)
        self.assertEqual(result.stdout, b"")
        self.assertIn(b"Invalid sample at line 1", result.stderr)

    def test_long_zero_padded_valid_token(self):
        result = self.run_sim(b"0" * 64 + b" 1\n")
        self.assertEqual(result.returncode, 0)

    def test_examples(self):
        for path, expected, args in [
            ("debounce_samples.txt", "debounce_expected.txt", []),
            ("debounce_annotated_samples.txt", "debounce_expected.txt", []),
            ("debounce_slow_samples.txt", "debounce_slow_expected.txt", ["--threshold-ms", "50"]),
        ]:
            sample = ROOT / "tests" / path
            before = sample.read_bytes()
            result = self.run_sim(before, *args)
            self.assertEqual(result.returncode, 0)
            self.assertEqual(result.stdout, (ROOT / "tests" / expected).read_bytes())
            self.assertEqual(sample.read_bytes(), before)

    def test_summary_counts_complete_stream_without_timestamps(self):
        for sample, args, expected in [
            ("debounce_samples.txt", ["--summary"], b"samples=9 pressed=1 released=1\n"),
            ("debounce_annotated_samples.txt", ["--summary"], b"samples=9 pressed=1 released=1\n"),
            ("debounce_slow_samples.txt", ["--threshold-ms", "50", "--summary"], b"samples=10 pressed=1 released=1\n"),
        ]:
            data = (ROOT / "tests" / sample).read_bytes()
            result = self.run_sim(data, *args)
            self.assertEqual(result.returncode, 0)
            self.assertEqual(result.stdout, expected)
            self.assertEqual(result.stderr, b"")
        self.assertEqual(self.run_sim(b"# note\n\n", "--summary").stdout,
                         b"samples=0 pressed=0 released=0\n")

    def test_summary_refuses_partial_report_and_duplicate_arguments(self):
        data = (ROOT / "tests/debounce_samples.txt").read_bytes()
        result = self.run_sim(data + b"invalid\n", "--summary")
        self.assertEqual(result.returncode, 2)
        self.assertEqual(result.stdout, b"")
        self.assertIn(b"Invalid sample", result.stderr)
        for args in [("--summary", "--summary"),
                     ("--threshold-ms", "35", "--threshold-ms", "50"),
                     ("--summary", "--threshold-ms", "0")]:
            result = self.run_sim(data, *args)
            self.assertEqual(result.returncode, 2)
            self.assertEqual(result.stdout, b"")

    @unittest.skipUnless(sys.platform.startswith("linux") and os.path.exists("/dev/full"),
                         "Linux output failure device required")
    def test_failed_output_is_not_success(self):
        for args in [[], ["--summary"]]:
            with open("/dev/full", "wb") as output:
                result = subprocess.run([str(self.exe), *args],
                                        input=(ROOT / "tests/debounce_samples.txt").read_bytes(),
                                        stdout=output, stderr=subprocess.PIPE, timeout=3)
            self.assertEqual(result.returncode, 1)
            self.assertIn(b"Failed to write", result.stderr)


if __name__ == "__main__":
    unittest.main()
