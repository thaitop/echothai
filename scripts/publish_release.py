#!/usr/bin/env python3
"""Publish a built EchoThai firmware to the R2 release host for OTA and the web flasher.

Build first (pio run -e metalio_eink4_plus), then run:
    python3 scripts/publish_release.py            # upload
    python3 scripts/publish_release.py --dry-run  # show what would be uploaded

The tag is et-<N> from [crosspoint] echo_release in platformio.ini, and the host is
[crosspoint] ota_host. The firmware files go up first, then flasher.json (the web
flasher manifest) and latest.json last, so no reader sees a tag whose file is
missing. A release that is already published is not replaced unless --force is given. Uploads use `npx wrangler r2 object put --remote`
(wrangler must be logged in).
"""

import argparse
import configparser
import datetime
import json
import struct
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENV = "metalio_eink4_plus"
BUCKET = "echothai-releases"
# The web flasher writes two parts that skip nvs, so the device secret survives
# an install: bootloader + partition table up to nvs, then otadata + app from here.
APP_PART_OFFSET = 0xE000
APP0_OFFSET = 0x10000
PARTITION_TABLE_OFFSET = 0x8000


def read_release() -> tuple[str, str, str]:
    """Returns (tag, firmware version, host) from [crosspoint] in platformio.ini."""
    ini = configparser.ConfigParser(interpolation=None, inline_comment_prefixes=(";",))
    ini.read(ROOT / "platformio.ini")
    section = ini["crosspoint"]
    n = int(section["echo_release"])
    return f"et-{n}", f"{section['version']}-et{n}", section["ota_host"].rstrip("/")


def split_factory(image: bytes, firmware: bytes) -> tuple[bytes, bytes]:
    """Returns the web flasher's (boot, app) parts of a factory image."""
    for pos in range(PARTITION_TABLE_OFFSET, PARTITION_TABLE_OFFSET + 0xC00, 32):
        entry = image[pos : pos + 32]
        if entry[:2] != b"\xaa\x50":
            break
        if entry[2:4] == b"\x01\x02":  # data, nvs
            offset, size = struct.unpack("<II", entry[4:12])
            break
    else:
        offset = size = None
    if offset is None or offset + size != APP_PART_OFFSET:
        sys.exit(f"factory image: nvs must end at {APP_PART_OFFSET:#x} (partitions.csv changed?)")
    # A factory image from another build would flash a different app than OTA serves.
    if image[APP0_OFFSET : APP0_OFFSET + len(firmware)] != firmware:
        sys.exit("firmware.factory.bin does not hold firmware.bin: rebuild before publishing")
    return image[:offset], image[offset + size :]


def is_published(url: str) -> bool:
    # Cloudflare answers 403 to the default Python-urllib User-Agent.
    request = urllib.request.Request(url, method="HEAD", headers={"User-Agent": "echothai-publish"})
    try:
        with urllib.request.urlopen(request, timeout=30):
            return True
    except urllib.error.HTTPError as e:
        if e.code == 404:
            return False
        raise


def r2_put(key: str, path: Path, content_type: str, dry_run: bool) -> None:
    cmd = ["npx", "wrangler", "r2", "object", "put", f"{BUCKET}/{key}", "--remote",
           "--file", str(path), "--content-type", content_type]
    print("$", " ".join(cmd))
    if not dry_run:
        subprocess.run(cmd, cwd=ROOT / "release-host", check=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--dry-run", action="store_true", help="print the uploads without running them")
    parser.add_argument("--force", action="store_true", help="replace a release that is already published")
    args = parser.parse_args()

    tag, version, host = read_release()
    build = ROOT / ".pio" / "build" / ENV
    firmware = build / "firmware.bin"
    factory = build / "firmware.factory.bin"
    for path in (firmware, factory):
        if not path.is_file():
            sys.exit(f"{path} not found: run pio run -e {ENV} first")
    # A stale build would publish a firmware that reports a different version.
    # The version is a C string in the image, so match it with its NUL ("-et1" is not "-et10").
    if version.encode() + b"\0" not in firmware.read_bytes():
        sys.exit(f"{firmware} does not contain version {version}: rebuild before publishing")

    boot, app = split_factory(factory.read_bytes(), firmware.read_bytes())

    name = f"echothai-{tag}-{ENV}.bin"  # OtaUpdater.cpp looks for this name
    key = f"{tag}/{name}"
    boot_key = f"{tag}/echothai-{tag}-boot.bin"
    app_key = f"{tag}/echothai-{tag}-app.bin"
    # ESP Web Tools manifest; paths are relative to flasher.json at the host root.
    # "version", "date", "size" and "firmware" (the SD-card download) are for the page.
    manifest = {
        "name": "EchoThai – Metalio E-Ink4-Plus",
        "version": tag.replace("-", ""),
        "date": datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=7))).date().isoformat(),
        "size": len(boot) + len(app),
        "firmware": key,
        "new_install_prompt_erase": False,
        "new_install_improv_wait_time": 0,  # the firmware has no Improv
        "builds": [{
            "chipFamily": "ESP32-S31",
            "parts": [{"path": boot_key, "offset": 0}, {"path": app_key, "offset": APP_PART_OFFSET}],
        }],
    }
    latest = {
        "tag_name": tag,
        "assets": [{"name": name, "size": firmware.stat().st_size, "browser_download_url": f"{host}/{key}"}],
    }
    # Devices on et-<N> never take a new build under the same tag: bump echo_release instead.
    if not args.force and is_published(f"{host}/{key}"):
        sys.exit(f"{tag} is already published: bump [crosspoint] echo_release, rebuild, and run again")
    print(f"Publishing {version} ({firmware.stat().st_size} bytes) as {tag}")

    r2_put(key, firmware, "application/octet-stream", args.dry_run)
    with tempfile.TemporaryDirectory() as tmp:
        parts = {boot_key: boot, app_key: app}
        for part_key, data in parts.items():
            path = Path(tmp) / Path(part_key).name
            path.write_bytes(data)
            r2_put(part_key, path, "application/octet-stream", args.dry_run)
        for json_key, body in (("flasher.json", manifest), ("latest.json", latest)):
            path = Path(tmp) / json_key
            path.write_text(json.dumps(body, ensure_ascii=False, indent=2), encoding="utf-8")
            r2_put(json_key, path, "application/json", args.dry_run)
    print(f"Done. Check: curl -s {host}/latest.json and open {host}/")
    return 0


if __name__ == "__main__":
    sys.exit(main())
