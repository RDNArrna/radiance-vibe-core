#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build/run synthetic C++20 fixtures, no GPU driver or Minecraft needed."""
import argparse, os, subprocess, tempfile
from pathlib import Path
HERE = Path(__file__).resolve().parent
def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("mcvr", type=Path)
    p.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    p.add_argument("--sanitize", action="store_true")
    a = p.parse_args()
    root = a.mcvr.resolve(strict=True)
    fixtures = sorted((HERE/"tests").glob("*.cpp"))
    with tempfile.TemporaryDirectory(prefix="radiance-vibe-test-") as temp:
        for fixture in fixtures:
            exe=Path(temp)/(fixture.stem+".exe")
            flags=["-std=c++20","-O2","-g","-Wall","-Wextra","-pthread"]
            if a.sanitize:
                flags += ["-fsanitize=address,undefined","-fno-omit-frame-pointer"]
            subprocess.run([a.cxx,*flags,"-I",str(root/"src"),str(fixture),"-o",str(exe)],check=True)
            env = dict(os.environ)
            if fixture.stem == "entity_highwater":
                env["MCVR_R42_ENTITY_SHRINK"] = "1"
            subprocess.run([str(exe)], check=True, env=env)
            if fixture.stem == "chunk_address_reuse":
                subprocess.run([str(exe), "off"], check=True, env=env)
            print(f"PASS: {fixture.stem}",flush=True)
    print(f"{len(fixtures)}/{len(fixtures)} synthetic fixtures passed.")
if __name__ == "__main__":
    main()
