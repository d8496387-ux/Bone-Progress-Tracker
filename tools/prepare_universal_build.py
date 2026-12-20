#!/usr/bin/env python3
"""Create an isolated source tree for one Render/Geode compatibility target."""
from __future__ import annotations

import json
import shutil
import sys
from pathlib import Path

PROFILES = {
    "geode5": {"geode": "5.11.2", "gd": "2.2081"},
    "geode6": {"geode": "6.1.0", "gd": "2.2091"},
}
PLATFORMS = ("android", "win", "ios")


def main() -> int:
    if len(sys.argv) != 2 or sys.argv[1] not in PROFILES:
        print("usage: prepare_universal_build.py geode5|geode6", file=sys.stderr)
        return 2

    family = sys.argv[1]
    profile = PROFILES[family]
    root = Path(__file__).resolve().parents[1]
    destination = root / ".build-universal" / family

    if destination.exists():
        shutil.rmtree(destination)

    ignored = shutil.ignore_patterns(
        ".git", ".github", ".build-universal", "build", "dist",
        "__pycache__", ".pytest_cache", ".venv"
    )
    shutil.copytree(root, destination, ignore=ignored)

    manifest_path = destination / "mod.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("id") != "damian.render":
        raise SystemExit("Unexpected mod ID; refusing to prepare a different project")

    manifest["geode"] = profile["geode"]
    manifest["gd"] = {platform: profile["gd"] for platform in PLATFORMS}
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )

    (destination / "BUILD_TARGET.txt").write_text(
        f"Geode {profile['geode']} / Geometry Dash {profile['gd']}\n",
        encoding="utf-8",
    )

    print(
        f"Prepared {destination}: Geode {profile['geode']}, "
        f"GD {profile['gd']} on Android, Windows and iOS"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
