"""Build both modules in isolation from the SDK revision locked in sources.json.

Default: python3 scripts/build_canopus.py --output work/canopus-build
Override tools with CANOPUS, CC and LD; --sdk accepts a pinned git checkout.
The default archive is verified before extraction; only the temporary snapshot
receives .canopus-commit, the SDK CLI's supported provenance marker.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
from tempfile import TemporaryDirectory
import tomllib

ROOT = Path(__file__).resolve().parents[1]
LOCK = json.loads((ROOT / "sources.json").read_text())["canopus"]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def prepare_sdk(destination, archive=None, checkout=None):
    if checkout:
        checkout = checkout.resolve()
        top = subprocess.check_output(
            ["git", "-C", str(checkout), "rev-parse", "--show-toplevel"], text=True,
        ).strip()
        head = subprocess.check_output(["git", "-C", str(checkout), "rev-parse", "HEAD"], text=True).strip()
        if Path(top).resolve() != checkout or head != LOCK["commit"]:
            raise ValueError("--sdk must be an independent checkout at the sources.json commit")
        archive = destination.parent / "sdk.tar"
        subprocess.run([
            "git", "-C", str(checkout), "archive", "--format=tar",
            "-o", str(archive), LOCK["commit"],
        ], check=True)
        with tarfile.open(archive) as source:
            source.extractall(destination, filter="data")
    else:
        archive = archive.resolve()
        if digest(archive.read_bytes()) != LOCK["source_tar_sha256"]:
            raise ValueError("SDK archive SHA-256 differs from sources.json")
        unpack = destination.parent / "unpack"
        with tarfile.open(archive) as source:
            source.extractall(unpack, filter="data")
        shutil.move(unpack / ("Canopus-" + LOCK["commit"]), destination)
    (destination / ".canopus-commit").write_text(LOCK["commit"] + "\n")
    target = tomllib.loads((destination / "targets" / LOCK["target_id"] / "target.toml").read_text())
    expected_target = {
        "revision": LOCK["target_pack_revision"],
        "firmware_sha256": LOCK["ap_sha256"],
        "firmware_build": LOCK["firmware_build"],
    }
    for key, expected in expected_target.items():
        if target[key] != expected:
            raise ValueError(f"SDK target mismatch: {key}")
    return destination


def validate_package(path, module):
    with tarfile.open(path) as package:
        names = package.getnames()
        if len(names) != len(set(names)):
            raise ValueError("duplicate package entries")
        manifest = json.load(package.extractfile("manifest.json"))
        expected = {
            "module_id": module["id"],
            "package_id": module["id"],
            "version": module["version"],
            "version_code": module["version_code"],
            "build_generation": module["version_code"],
            "canopus_abi": module["canopus_abi"],
            "lifecycle": module["lifecycle"],
            "target_pack_revision": LOCK["target_pack_revision"],
        }
        for key, value in expected.items():
            if manifest[key] != value:
                raise ValueError(f"package mismatch: {key}")
        environment = manifest["reproducibility"]["build_environment"]
        if environment.split(", sdk ")[-1] != LOCK["commit"]:
            raise ValueError("package SDK provenance mismatch")
        if len(manifest["artifacts"]) != 1:
            raise ValueError("expected exactly one target artifact")
        artifact = manifest["artifacts"][0]
        expected_artifact = {
            "target_id": LOCK["target_id"],
            "firmware_sha256": LOCK["ap_sha256"],
            "target_pack_revision": LOCK["target_pack_revision"],
        }
        for key, value in expected_artifact.items():
            if artifact[key] != value:
                raise ValueError(f"artifact mismatch: {key}")
        required = {"manifest.json", artifact["path"], artifact["receipt_path"]}
        if set(names) != required:
            raise ValueError("unexpected or missing package entries")
        for file_key, hash_key in (("path", "sha256"), ("receipt_path", "receipt_sha256")):
            if digest(package.extractfile(artifact[file_key]).read()) != artifact[hash_key]:
                raise ValueError(f"package hash mismatch: {file_key}")
    return digest(path.read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sdk = parser.add_mutually_exclusive_group()
    sdk.add_argument("--sdk", type=Path)
    sdk.add_argument("--sdk-archive", type=Path, default=ROOT / "work/migrated/review-host/canopus.tar.gz")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--canopus", default=os.environ.get("CANOPUS", "canopus"))
    parser.add_argument("--cc", default=os.environ.get("CC"), help="ARM Clang executable (or CC)")
    parser.add_argument("--ld", default=os.environ.get("LD"), help="LLD executable (or LD)")
    args = parser.parse_args()
    if "/" in args.canopus:
        args.canopus = str(Path(args.canopus).absolute())
    output = args.output.resolve()
    try:
        with TemporaryDirectory(prefix="cycling-build-") as temporary:
            temporary = Path(temporary)
            snapshot = prepare_sdk(temporary / "sdk", args.sdk_archive, args.sdk)
            env = dict(os.environ, CANOPUS_ROOT=str(snapshot))
            for key, tool in (("CC", args.cc), ("LD", args.ld)):
                if tool:
                    env[key] = str(Path(tool).absolute()) if "/" in tool else tool
            results = {}
            packages = []
            for relative in ("canopus", "canopus/ride_end_reminder"):
                original = ROOT / relative
                # Keep the reminder's relative include of the shared status page.
                project = temporary / relative
                shutil.copytree(
                    original, project,
                    ignore=shutil.ignore_patterns(
                        "build", "dist", "*.canopus", "ride_end_reminder", "tests",
                    ),
                )
                module = tomllib.loads((project / "Canopus.toml").read_text())["module"]
                package = project / (module["id"] + "-" + module["version"] + ".canopus")
                commands = [
                    ["build", "--target", LOCK["target_id"]],
                    ["package", "--output", str(package)],
                    ["package", "verify", str(package)],
                ]
                for command in commands:
                    subprocess.run([args.canopus, *command], cwd=project, env=env, check=True)
                sha = validate_package(package, module)
                packages.append(package)
                results[package.name] = sha
            output.mkdir(parents=True, exist_ok=True)
            with TemporaryDirectory(prefix=".canopus-", dir=output) as staging_directory:
                staging = Path(staging_directory)
                for package in packages:
                    shutil.copy2(package, staging / package.name)
                for package in packages:
                    (staging / package.name).replace(output / package.name)
            print(json.dumps({"sdk_commit": LOCK["commit"], "packages": results}, indent=2))
    except (OSError, ValueError, KeyError, tarfile.TarError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
