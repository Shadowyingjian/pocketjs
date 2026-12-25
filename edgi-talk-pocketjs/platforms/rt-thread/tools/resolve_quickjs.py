#!/usr/bin/env python3
"""Locate the QuickJS-NG sources bundled by the locked rquickjs-sys crate."""
import json
import subprocess
import sys
from pathlib import Path


def resolve(repo_root: Path) -> Path:
    for command in (
        ["cargo", "metadata", "--offline", "--format-version", "1"],
        ["cargo", "metadata", "--format-version", "1"],
    ):
        result = subprocess.run(command, cwd=repo_root, capture_output=True,
                                text=True, check=False)
        if result.returncode != 0:
            continue
        metadata = json.loads(result.stdout)
        for package in metadata.get("packages", []):
            if package.get("name") != "rquickjs-sys":
                continue
            directory = Path(package["manifest_path"]).parent / "quickjs"
            if (directory / "quickjs.c").is_file():
                return directory
    raise RuntimeError("rquickjs-sys QuickJS-NG source directory was not found")


if __name__ == "__main__":
    root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd()
    print(resolve(root))
