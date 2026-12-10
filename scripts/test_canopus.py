"""Run the cycling module regression test with ASan and UBSan on the host."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, required=True, help="pinned Canopus source directory")
    args = parser.parse_args()
    include = args.sdk.resolve() / "sdk" / "c"
    if not (include / "canopus_module_entry.h").is_file():
        parser.error(f"Canopus SDK header is missing from {include}")

    module = Path(__file__).resolve().parents[1] / "canopus"
    sources = [
        module / "tests" / "host_module.c",
        module / "ride_module.c",
        module / "ride_start_179.c",
        module / "ride_page_179.c",
        module / "ride_cards.c",
    ]
    with TemporaryDirectory(prefix="ride-canopus-test-") as directory:
        executable = Path(directory) / "host_module"
        command = [
            "clang", "-g", "-O1", "-Wall", "-Wextra", "-Werror",
            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
            "-DRIDE179_HOST", f"-I{include}", f"-I{module}",
            *map(str, sources), "-o", str(executable),
        ]
        subprocess.run(command, check=True)
        subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
