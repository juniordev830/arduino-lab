"""Build a reproducible source-only Arduino lab archive."""
import argparse
import hashlib
import io
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[1]
FILES = (
    "LICENSE", "README.md", "CHANGELOG.md",
    ".github/workflows/ci.yml", ".github/workflows/portfolio-checks.yml",
    "docs/ENGENHARIA_REVERSA.md", "docs/GUIA_DE_VALIDACAO.md",
    "docs/specs/roteiro-anotado-debounce.md",
    "experiments/blink/README.md", "experiments/blink/blink.ino",
    "experiments/button-debounce/README.md", "experiments/button-debounce/button-debounce.ino",
    "experiments/button-debounce/debounce.c", "experiments/button-debounce/debounce.h",
    "experiments/serial-blink/README.md", "experiments/serial-blink/serial-blink.ino",
    "experiments/serial-blink/timing.h",
    "tests/blink_sketch_test.cpp", "tests/debounce_annotated_samples.txt",
    "tests/debounce_expected.txt", "tests/debounce_samples.txt",
    "tests/debounce_slow_expected.txt", "tests/debounce_slow_samples.txt",
    "tests/debounce_test.c", "tests/serial_blink_test.cpp",
    "tests/test_simulator.py", "tests/test_package.py",
    "tools/debounce_sim.c", "tools/package_release.py",
)


def build(output: Path):
    files = {}
    for name in FILES:
        path = ROOT / name
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Missing or linked source: {name}")
        files[name] = path.read_bytes()
    files["SHA256SUMS"] = "".join(
        f"{hashlib.sha256(value).hexdigest()}  {name}\n"
        for name, value in sorted(files.items())
    ).encode()
    data = io.BytesIO()
    with zipfile.ZipFile(data, "w", compression=zipfile.ZIP_STORED) as archive:
        for name, value in sorted(files.items()):
            entry = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            archive.writestr(entry, value)
    with output.open("xb") as destination:
        destination.write(data.getbuffer())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    build(args.output)
