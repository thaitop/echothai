#!/usr/bin/env python3
"""Turn an EchoThai release's files into the web flasher's firmware files.

Usage: assemble.py <site_dir> <tag> <date> [notes_file]

<site_dir> holds the flasher page and, from release <tag> (et-<N>):
  firmware.bin          the OTA image (served as the SD-card download)
  firmware.factory.bin  the full flash image
  LICENSE.txt           GPLv3 and third-party notices of the release
This writes boot.bin (bootloader and partition table, up to nvs), app.bin (from
the end of nvs: otadata and app) and flasher.json (the ESP Web Tools manifest),
then deletes the factory image. Skipping nvs keeps the device secret on install.
[notes_file] is the release's notes; the bullets under its "มีอะไรใหม่:" line
become the page's "what's new" list.
"""

import json
import re
import struct
import sys
from pathlib import Path

APP_PART_OFFSET = 0xE000
APP0_OFFSET = 0x10000
PARTITION_TABLE_OFFSET = 0x8000


NOTES_HEADING = "มีอะไรใหม่:"
BULLET = re.compile(r"( *)[-*] +(.*)")


def parse_notes(body: str) -> list[dict]:
    """Bullets under the "มีอะไรใหม่:" line of the release notes.

    Top-level bullets become items; indented bullets become their sub-items.
    The list ends at the first non-blank line that is not a bullet.
    """
    lines = body.replace("\r\n", "\n").split("\n")
    try:
        start = [line.strip() for line in lines].index(NOTES_HEADING) + 1
    except ValueError:
        return []
    notes: list[dict] = []
    for line in lines[start:]:
        if not line.strip():
            continue
        match = BULLET.fullmatch(line.rstrip())
        if not match:
            break
        indent, text = match.groups()
        if indent and notes:
            notes[-1]["items"].append(text)
        else:
            notes.append({"text": text, "items": []})
    return notes


def find_nvs(image: bytes) -> tuple[int, int] | None:
    """(offset, size) of the nvs partition in the image's partition table."""
    for pos in range(PARTITION_TABLE_OFFSET, PARTITION_TABLE_OFFSET + 0xC00, 32):
        entry = image[pos : pos + 32]
        if entry[:2] != b"\xaa\x50":
            break
        if entry[2:4] == b"\x01\x02":  # data, nvs
            return struct.unpack("<II", entry[4:12])
    return None


def assemble(site: Path, tag: str, date: str, notes_body: str = "") -> list[str]:
    match = re.fullmatch(r"et-(\d+)", tag)
    if not match:
        return [f"tag {tag} is not et-<N>"]
    paths = {name: site / name for name in ("firmware.bin", "firmware.factory.bin", "LICENSE.txt")}
    missing = [f"missing {name}" for name, path in paths.items() if not path.is_file()]
    if missing:
        return missing
    image = paths["firmware.factory.bin"].read_bytes()
    firmware = paths["firmware.bin"].read_bytes()
    nvs = find_nvs(image)
    if nvs is None or nvs[0] + nvs[1] != APP_PART_OFFSET:
        return [f"factory image: nvs must end at {APP_PART_OFFSET:#x} (partitions.csv changed?)"]
    # The flasher must install the same app that OTA serves.
    if image[APP0_OFFSET : APP0_OFFSET + len(firmware)] != firmware:
        return ["firmware.factory.bin does not hold firmware.bin"]
    offset, size = nvs
    boot, app = image[:offset], image[offset + size :]
    (site / "boot.bin").write_bytes(boot)
    (site / "app.bin").write_bytes(app)
    paths["firmware.factory.bin"].unlink()
    notes = parse_notes(notes_body)
    if notes_body.strip() and not notes:
        # Not fatal: the page then shows no list.
        print(f'::warning::release notes have no "{NOTES_HEADING}" line followed by "- " bullets')
    # "version", "date", "size", "notes", "firmware" and "license" are for the page.
    manifest = {
        "name": "EchoThai – Metalio E-Ink4-Plus",
        "version": f"et{match.group(1)}",
        "date": date,
        "size": len(boot) + len(app),
        "notes": notes,
        "firmware": "firmware.bin",
        "license": "LICENSE.txt",
        "new_install_prompt_erase": False,
        "new_install_improv_wait_time": 0,  # the firmware has no Improv
        "builds": [{
            "chipFamily": "ESP32-S31",
            "parts": [{"path": "boot.bin", "offset": 0}, {"path": "app.bin", "offset": APP_PART_OFFSET}],
        }],
    }
    text = json.dumps(manifest, ensure_ascii=False, indent=2) + "\n"
    (site / "flasher.json").write_text(text, encoding="utf-8")
    return []


def main() -> int:
    if len(sys.argv) not in (4, 5):
        print(__doc__.strip(), file=sys.stderr)
        return 2
    notes_body = Path(sys.argv[4]).read_text(encoding="utf-8") if len(sys.argv) == 5 else ""
    problems = assemble(Path(sys.argv[1]), sys.argv[2], sys.argv[3], notes_body)
    for problem in problems:
        print(f"FAIL: {problem}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
