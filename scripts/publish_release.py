#!/usr/bin/env python3
"""Publish a built EchoThai firmware to the R2 release host for OTA.

Build first (pio run -e metalio_eink4_plus), then run:
    python3 scripts/publish_release.py            # upload
    python3 scripts/publish_release.py --dry-run  # show what would be uploaded

The tag is et-<N> from [crosspoint] echo_release in platformio.ini, and the host is
[crosspoint] ota_host. The firmware goes up first and latest.json last, so devices
never see a tag whose file is missing. A release that is already published is not
replaced unless --force is given. Uploads use `npx wrangler r2 object put --remote`
(wrangler must be logged in).
"""

import argparse
import configparser
import json
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENV = "metalio_eink4_plus"
BUCKET = "echothai-releases"


def read_release() -> tuple[str, str, str]:
    """Returns (tag, firmware version, host) from [crosspoint] in platformio.ini."""
    ini = configparser.ConfigParser(interpolation=None, inline_comment_prefixes=(";",))
    ini.read(ROOT / "platformio.ini")
    section = ini["crosspoint"]
    n = int(section["echo_release"])
    return f"et-{n}", f"{section['version']}-et{n}", section["ota_host"].rstrip("/")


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
    firmware = ROOT / ".pio" / "build" / ENV / "firmware.bin"
    if not firmware.is_file():
        sys.exit(f"{firmware} not found: run pio run -e {ENV} first")
    # A stale build would publish a firmware that reports a different version.
    # The version is a C string in the image, so match it with its NUL ("-et1" is not "-et10").
    if version.encode() + b"\0" not in firmware.read_bytes():
        sys.exit(f"{firmware} does not contain version {version}: rebuild before publishing")

    name = f"echothai-{tag}-{ENV}.bin"  # OtaUpdater.cpp looks for this name
    key = f"{tag}/{name}"
    latest = {
        "tag_name": tag,
        "assets": [{"name": name, "size": firmware.stat().st_size, "browser_download_url": f"{host}/{key}"}],
    }
    # Devices on et-<N> never take a new build under the same tag: bump echo_release instead.
    if not args.force and is_published(f"{host}/{key}"):
        sys.exit(f"{tag} is already published: bump [crosspoint] echo_release, rebuild, and run again")
    print(f"Publishing {version} ({firmware.stat().st_size} bytes) as {tag}")

    r2_put(key, firmware, "application/octet-stream", args.dry_run)
    with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as tmp:
        json.dump(latest, tmp, indent=2)
    try:
        r2_put("latest.json", Path(tmp.name), "application/json", args.dry_run)
    finally:
        Path(tmp.name).unlink()
    print(f"Done. Check: curl -s {host}/latest.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
