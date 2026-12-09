"""Build the pinned Canopus Rust binding libraries for Cortex-M33 in a local cache."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tarfile
from tempfile import TemporaryDirectory
import tomllib


LOCK = Path(__file__).resolve().parents[1] / "sources.json"


def verified_archive(url, path, sha256):
    def validate(source):
        with source.open("rb") as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest() != sha256:
                raise ValueError(f"archive SHA-256 mismatch: {source.name}")

    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_file():
        validate(path)
        return path
    with TemporaryDirectory(dir=path.parent) as directory:
        temporary = Path(directory) / path.name
        subprocess.run([
            "curl", "--proto", "=https", "--fail", "--silent", "--show-error",
            "--location", "--retry", "1", "--max-time", "120",
            "--output", str(temporary), url,
        ], check=True)
        validate(temporary)
        temporary.replace(path)
    return path


def extract(archive, parent):
    with tarfile.open(archive) as source:
        source.extractall(parent, filter="data")


def run(cache, profile):
    lock = profile["canopus"]
    device = profile["device"]
    target = lock["target_triplet"]
    revision = lock["commit"]
    source_archive = verified_archive(
        f"https://codeload.github.com/AstralSightStudios/Canopus/tar.gz/{revision}",
        cache / "sources" / "Canopus-source.tar.gz",
        lock["source_tar_sha256"],
    )
    extract(source_archive, source_archive.parent)
    source = source_archive.parent / f"Canopus-{revision}"
    with (source / "targets" / lock["target_id"] / "target.toml").open("rb") as stream:
        manifest = tomllib.load(stream)
    expected = {
        "board_revision": device["product"].rsplit(".", 1)[-1],
        "firmware_version": device["firmware"],
        "firmware_build": lock["firmware_build"],
        "firmware_sha256": lock["ap_sha256"],
        "revision": lock["target_pack_revision"],
        "cpu": "cortex-m33",
    }
    for key, value in expected.items():
        if manifest[key] != value:
            raise ValueError(f"Canopus target metadata mismatch: {key}")

    sysroot = Path(subprocess.check_output(["rustc", "--print", "sysroot"], text=True).strip())
    rust_flags = ""
    installed = sysroot / "lib" / "rustlib" / target / "lib"
    if not installed.is_dir():
        manifest = sysroot / "lib" / "rustlib" / "multirust-channel-manifest.toml"
        with manifest.open("rb") as stream:
            component = tomllib.load(stream)["pkg"]["rust-std"]["target"][target]
        url = component["xz_url"]
        target_archive = verified_archive(
            url, cache / "rust-target" / url.rsplit("/", 1)[-1], component["xz_hash"],
        )
        extract(target_archive, target_archive.parent)
        local_sysroot = target_archive.parent / target_archive.name.removesuffix(".tar.xz") / f"rust-std-{target}"
        rust_flags = f"--sysroot={local_sysroot}"

    build_dir = cache / "cargo-check"
    env = {
        **os.environ,
        "CARGO_HOME": str(cache / "cargo-home"),
        "CARGO_TARGET_DIR": str(build_dir),
        "CARGO_ENCODED_RUSTFLAGS": rust_flags,
    }
    command = [
        "cargo", "build", "--locked", "--manifest-path", str(source / "Cargo.toml"),
        "-p", "canopus-target-private", "--no-default-features", "--features",
        lock["target_feature"], "--target", target,
    ]
    print(f"Canopus {revision} / {lock['target_feature']} / {target}", flush=True)
    print(subprocess.check_output(["rustc", "--version"], text=True).strip(), flush=True)
    subprocess.run(command, check=True, env=env)
    library = build_dir / target / "debug" / "libcanopus_target_private.rlib"
    if not library.is_file():
        raise ValueError("Cargo returned successfully but the target library is missing")
    print(f"Built {library}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True, help="local sources, compiler target, and build outputs")
    args = parser.parse_args()
    try:
        lock = json.loads(LOCK.read_text(encoding="utf-8"))
        run(args.cache.resolve(), lock)
    except (OSError, ValueError, KeyError, tarfile.TarError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
