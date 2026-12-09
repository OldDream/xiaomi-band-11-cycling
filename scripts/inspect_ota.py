"""Inspect the pinned stock OTA and optionally render a few stock icons locally."""

import argparse
from collections import Counter
from dataclasses import dataclass
from gettext import GNUTranslations
import hashlib
from io import BytesIO
import json
import os
from pathlib import Path
import struct
from zipfile import BadZipFile, ZipFile
import zlib


LOCK = Path(__file__).resolve().parents[1] / "sources.json"
ROM_HEADER = struct.Struct(">4I")
LV_HEADER = struct.Struct("<BBHHHHH")
SPORTS_PREFIX = "/app/sports/"
SPORTS_LOCALE = "/i18n/zh_CN/LC_MESSAGES/messages.mo"
SPORTS_TEXT_KEYS = ("dsc_speed.sport", "dsc_speed_avg.sport", "name_distance.sport")
SPORTS_UNIT_KEYS = ("unit_meter.sport", "unit_kilometer.sport")
SPORTS_VIEW_LITERALS = ("render_sport_realtime_view", "render_sports_realtime_view")
IMAGE_CANDIDATES = (
    "realtime/pause.bin",
    "realtime/resume.bin",
    "realtime/end.bin",
    "realtime/change_item_ride.bin",
    "setting/auto_pause.bin",
    "icon/64/ride_outdoor.bin",
)


def aligned(offset):
    return (offset + 15) & ~15


@dataclass(frozen=True)
class Entry:
    kind: int
    start: int
    size: int


def romfs_index(image):
    magic, size, _ = struct.unpack_from(">8sII", image)
    if magic != b"-rom1fs-" or not 32 <= size <= len(image):
        raise ValueError("invalid ROMFS superblock")
    checksum_area = image[:min(512, size)]
    if sum(word for (word,) in struct.iter_unpack(">I", checksum_area)) & 0xFFFFFFFF:
        raise ValueError("ROMFS superblock checksum mismatch")

    def read_entry(offset):
        if offset < 16 or offset % 16 or offset + ROM_HEADER.size >= size:
            raise ValueError(f"invalid ROMFS entry offset {offset}")
        next_word, info, length, _ = ROM_HEADER.unpack_from(image, offset)
        name_start = offset + ROM_HEADER.size
        name_end = image.index(0, name_start, size)
        name = image[name_start:name_end].decode("utf-8")
        if "/" in name or not name:
            raise ValueError(f"invalid ROMFS name at offset {offset}")
        entry = Entry(next_word & 7, aligned(name_end + 1), length)
        if entry.kind == 2 and entry.start + entry.size > size:
            raise ValueError(f"ROMFS file extends past the image at offset {offset}")
        return next_word & ~15, info, name, entry

    root_offset = aligned(image.index(0, 16, size) + 1)
    _, first_child, _, root = read_entry(root_offset)
    if root.kind != 1:
        raise ValueError("ROMFS root is not a directory")

    entries = {}
    visited = set()
    pending = [(first_child, "")]
    while pending:
        offset, parent = pending.pop()
        while offset:
            if offset in visited:
                raise ValueError(f"repeated ROMFS offset {offset}")
            visited.add(offset)
            offset, child, name, entry = read_entry(offset)
            if name in (".", ".."):
                continue
            path = f"{parent}/{name}"
            if path in entries:
                raise ValueError(f"duplicate ROMFS path {path}")
            entries[path] = entry
            if entry.kind == 1:
                pending.append((child, path))
    return entries, size


def entry_bytes(image, entry):
    if entry.kind != 2:
        raise ValueError("requested ROMFS entry is not a regular file")
    return image[entry.start:entry.start + entry.size]


def indexed_image(data):
    magic, color, flags, width, height, stride, reserved = LV_HEADER.unpack_from(data)
    if (magic, color, flags, reserved) != (0x19, 0x0A, 0, 0):
        raise ValueError("expected an uncompressed LVGL v9 I8 image")
    if not (0 < width <= stride and 0 < height and len(data) == 12 + 1024 + stride * height):
        raise ValueError("LVGL I8 dimensions do not match the payload")
    return width, height, stride


def icon_png(data, width, height, stride):
    def chunk(kind, payload):
        return (struct.pack(">I", len(payload)) + kind + payload
                + struct.pack(">I", zlib.crc32(kind + payload)))

    palette = [bytes((red, green, blue, alpha))
               for blue, green, red, alpha in struct.iter_unpack("4B", data[12:1036])]
    pixels = data[1036:]
    scanlines = b"".join(
        b"\x00" + b"".join(palette[index] for index in pixels[start:start + width])
        for start in range(0, stride * height, stride)
    )
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(scanlines))
            + chunk(b"IEND", b""))


def write_output(path, package, content):
    if path.resolve() == package.resolve() or (path.exists() and path.samefile(package)):
        raise ValueError("output path overlaps the input OTA")
    path.write_bytes(content)


def sports_ui_strings(main_image, resources, entries):
    locale = GNUTranslations(BytesIO(entry_bytes(resources, entries[SPORTS_LOCALE])))
    labels = {key: locale.gettext(key) for key in SPORTS_TEXT_KEYS}
    labels.update({key: locale.ngettext(key, key, 1) for key in SPORTS_UNIT_KEYS})
    return {
        "locale_path": SPORTS_LOCALE,
        "labels": labels,
        "ap_c_string_occurrences": {
            key: main_image.count(key.encode("ascii") + b"\0")
            for key in (*labels, *SPORTS_VIEW_LITERALS)
        },
    }


def inspect(package, lock, icon_dir):
    expected = lock["ota"]
    target = lock["canopus"]
    with package.open("rb") as stream:
        archive_hash = hashlib.file_digest(stream, "sha256").hexdigest()
        if archive_hash != expected["sha256"] or os.fstat(stream.fileno()).st_size != expected["bytes"]:
            raise ValueError("OTA size or SHA-256 differs from sources.json")
        stream.seek(0)
        with ZipFile(stream) as archive:
            members = []
            for info in archive.infolist():
                with archive.open(info) as member:
                    checksum = hashlib.file_digest(member, "sha256").hexdigest()
                members.append({"name": info.filename, "bytes": info.file_size, "sha256": checksum})
            main_image = archive.read("vela_ap.bin")
            resources = archive.read("vela_resource.bin")

    ap_hash = hashlib.sha256(main_image).hexdigest()
    build = target["firmware_build"]
    build_count = main_image.count(build.encode("ascii"))
    if ap_hash != target["ap_sha256"] or not build_count:
        raise ValueError("AP image does not match the pinned Canopus target")

    entries, rom_size = romfs_index(resources)
    resource_version = entry_bytes(resources, entries["/version"]).decode("ascii").strip()
    if resource_version != f"res.version={lock['device']['firmware']}":
        raise ValueError("unexpected resource version")
    sports = {path: item for path, item in entries.items()
              if path.startswith(SPORTS_PREFIX) and item.kind == 2}
    counts = Counter(path.removeprefix(SPORTS_PREFIX).split("/", 1)[0] for path in sports)
    candidates = []
    for relative in IMAGE_CANDIDATES:
        path = SPORTS_PREFIX + relative
        data = entry_bytes(resources, sports[path])
        width, height, stride = indexed_image(data)
        candidates.append({
            "path": path,
            "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
            "lvgl_i8_px": [width, height],
            "stride_bytes": stride,
            "ap_c_string_occurrences": main_image.count(path.encode("utf-8") + b"\0"),
        })
        if icon_dir:
            icon_dir.mkdir(parents=True, exist_ok=True)
            image_path = icon_dir / (relative.replace("/", "-").removesuffix(".bin") + ".png")
            write_output(image_path, package, icon_png(data, width, height, stride))

    return {
        "device": lock["device"],
        "ota": {"asset": expected["asset"], "bytes": expected["bytes"], "sha256": archive_hash,
                "zip_members": members},
        "canopus_target_id": target["target_id"],
        "ap_build_string": build,
        "ap_build_string_occurrences": build_count,
        "ap_sha256_matches_target": True,
        "resource_romfs": {"size_bytes": rom_size, "entries": len(entries),
                           "root_entries": sorted(path for path in entries if path.count("/") == 1),
                           "version_record": resource_version},
        "sports_regular_files": len(sports),
        "sports_counts_by_directory": dict(sorted(counts.items())),
        "sports_ui_strings": sports_ui_strings(main_image, resources, entries),
        "image_candidates": candidates,
        "realtime_paths": sorted(path for path in sports if path.startswith(SPORTS_PREFIX + "realtime/")),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ota", type=Path)
    parser.add_argument("--output", type=Path, help="write the JSON report to this path")
    parser.add_argument("--icons", type=Path, help="write PNG previews of selected icons to this directory")
    args = parser.parse_args()
    try:
        lock = json.loads(LOCK.read_text(encoding="utf-8"))
        report = inspect(args.ota, lock, args.icons)
        content = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
        if args.output:
            write_output(args.output, args.ota, content.encode("utf-8"))
        else:
            print(content, end="")
    except (OSError, KeyError, ValueError, BadZipFile, struct.error) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
