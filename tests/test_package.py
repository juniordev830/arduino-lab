"""Verify reproducibility, integrity and compilation from an extracted package."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from package_release import build, FILES


class PackageTest(unittest.TestCase):
    def test_source_archive(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            first = folder / "first.zip"
            second = folder / "second.zip"
            build(first)
            build(second)
            self.assertEqual(first.read_bytes(), second.read_bytes())
            initial = first.read_bytes()
            with self.assertRaises(FileExistsError):
                build(first)
            self.assertEqual(first.read_bytes(), initial)
            root = folder / "source"
            with zipfile.ZipFile(first) as archive:
                self.assertIsNone(archive.testzip())
                self.assertEqual(set(archive.namelist()), set(FILES) | {"SHA256SUMS"})
                archive.extractall(root)
            for line in (root / "SHA256SUMS").read_text().splitlines():
                digest, name = line.split("  ", 1)
                self.assertEqual(hashlib.sha256((root / name).read_bytes()).hexdigest(), digest)
            commands = [
                ["gcc", "-std=c11", "tests/debounce_test.c", "experiments/button-debounce/debounce.c"],
                ["g++", "-std=c++17", "tests/blink_sketch_test.cpp"],
                ["g++", "-std=c++17", "tests/serial_blink_test.cpp"],
            ]
            for index, command in enumerate(commands):
                executable = folder / f"test-{index}"
                subprocess.run([*command, "-Wall", "-Wextra", "-Werror", "-pedantic",
                                "-o", str(executable)], cwd=root, check=True)
                subprocess.run([str(executable)], cwd=root, check=True, timeout=3)
            subprocess.run([sys.executable, "tests/test_simulator.py"], cwd=root, check=True)


if __name__ == "__main__":
    unittest.main()
