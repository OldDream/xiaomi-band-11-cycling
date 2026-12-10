"""Run both cycling modules with ASan and UBSan on the host."""

import argparse
import os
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
    suites = [
        ("host_module", "RIDE179_HOST", sources),
        ("host_reminder", "RIDE_REMINDER_HOST", [
            module / "tests" / "host_reminder.c",
            module / "ride_end_reminder" / "ride_end_reminder.c",
        ]),
    ]
    with TemporaryDirectory(prefix="ride-canopus-test-") as directory:
        for name, define, suite_sources in suites:
            executable = Path(directory) / name
            command = [
                os.environ.get("HOST_CC", "clang"), "-g", "-O1", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                f"-D{define}", f"-I{include}", f"-I{module}",
                f"-I{module / 'ride_end_reminder'}", f"-I{module / 'tests'}",
                *map(str, suite_sources), "-o", str(executable),
            ]
            print(f"Running {name} (ASan + UBSan)", flush=True)
            subprocess.run(command, check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
