#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check/apply/reverse version-locked source patches. No download or build."""
import argparse, hashlib, json, subprocess
from pathlib import Path
HERE = Path(__file__).resolve().parent

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tree", choices=["native", "java"])
    parser.add_argument("root", type=Path)
    parser.add_argument("--advanced-post-copy", action="store_true")
    parser.add_argument("--apply", action="store_true", help="default: validation only")
    parser.add_argument("--reverse", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    lock = json.loads((HERE / "source-lock.json").read_text())[args.tree]
    assert root.is_dir()
    if args.advanced_post_copy and args.tree != "native":
        parser.error("--advanced-post-copy applies to native only")
    stages = list(lock["stages"])
    if args.advanced_post_copy:
        for path, sha in lock["optionalGuard"].items():
            if digest(root / path) != sha:
                raise SystemExit(f"Optional public shader guard mismatch: {path}")
        stages += lock["optional"]
    if args.reverse:
        stages.reverse()
    before, after = ("after", "before") if args.reverse else ("before", "after")
    direction = ["--reverse"] if args.reverse else []
    for stage in stages:
        patch = HERE / "patches" / stage["name"]
        if digest(patch) != stage["sha256"]:
            raise SystemExit(f"Corrupt patch: {patch.name}")
        for path, shas in stage["files"].items():
            if digest(root / path) != shas[before]:
                raise SystemExit(f"Source mismatch ({before}): {path}. Use a separate clean locked checkout.")
        # Run outside any surrounding repository: paths are relative to provided tree.
        subprocess.run(["git", "apply", "--check", *direction, str(patch)], cwd=root, check=True)
        print(f"CHECK OK: {patch.name} ({len(stage['files'])} paths)")
    if not args.apply:
        return
    for stage in stages:
        patch = HERE / "patches" / stage["name"]
        subprocess.run(["git", "apply", *direction, str(patch)], cwd=root, check=True)
        for path, shas in stage["files"].items():
            if digest(root / path) != shas[after]:
                raise SystemExit(f"Post-apply mismatch: {path}")
        print(f"VERIFIED: {patch.name}")
if __name__ == "__main__":
    main()
