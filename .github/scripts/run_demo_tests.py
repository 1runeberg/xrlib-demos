# Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
# Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
# SPDX-License-Identifier: Apache-2.0

import argparse
import json
from pathlib import Path
import subprocess


parser = argparse.ArgumentParser()
parser.add_argument("build", type=Path)
parser.add_argument("config", choices=["Debug", "Release"])
parser.add_argument("features", choices=["full", "reduced", "core"])
args = parser.parse_args()

if not (args.build / "CMakeCache.txt").is_file():
    parser.error(f"Couldn't find the CMake build in {args.build}")

ctest = ["ctest", "--test-dir", str(args.build), "-C", args.config]
tests = json.loads(subprocess.check_output([*ctest, "--show-only=json-v1"]))["tests"]

# Only checkxr builds without xrvk
if args.features == "core":
    if tests:
        raise SystemExit("Found demo tests with xrvk disabled")

    print("No demo tests with xrvk disabled")
    raise SystemExit(0)

# Check that both test targets include the demos we're building
expected = {"demo-logic-tests": {"inputxr", "gltfxr"}, "demo-asset-tests": {"inputxr", "gltfxr"}}
if args.features == "full":
    expected["demo-logic-tests"].update({"handtrackingxr", "passthroughxr"})

found = {}
for test in tests:
    target = test["name"].split(".", 1)[0]
    demos = found.setdefault(target, set())
    for prop in test["properties"]:
        if prop["name"] == "LABELS":
            demos.update(label for label in prop["value"] if label.endswith("xr"))

if found != expected:
    raise SystemExit(f"Expected {expected}, found {found}")

subprocess.run([*ctest, "--output-on-failure", "--no-tests=error", "--timeout", "60"], check=True)
