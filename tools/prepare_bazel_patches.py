#!/usr/bin/env python3
"""Materialize Bazel 9 dependency patches as local, git-ignored build inputs."""

import sys
from pathlib import Path


PATCHES = {
    "googletest_bazel9.patch": """diff --git a/BUILD.bazel b/BUILD.bazel
index 1111111..2222222 100644
--- a/BUILD.bazel
+++ b/BUILD.bazel
@@ -1,3 +1,5 @@
+load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
+
 # Copyright 2017 Google Inc.
 # All Rights Reserved.
 #
diff --git a/MODULE.bazel b/MODULE.bazel
--- a/MODULE.bazel
+++ b/MODULE.bazel
@@ -34,7 +34,9 @@ module(
     name = "googletest",
     version = "1.17.0",
     compatibility_level = 1,
 )
 
+bazel_dep(name = "rules_cc", version = "0.2.17")
+
 # Only direct dependencies need to be listed below.
 # Please keep the versions in sync with the versions in the WORKSPACE file.
""",
    "nlohmann_json_bazel9.patch": """diff --git a/BUILD.bazel b/BUILD.bazel
index 1111111..2222222 100644
--- a/BUILD.bazel
+++ b/BUILD.bazel
@@ -1 +1,3 @@
+load("@rules_cc//cc:defs.bzl", "cc_library")
+
 cc_library(
diff --git a/MODULE.bazel b/MODULE.bazel
--- a/MODULE.bazel
+++ b/MODULE.bazel
@@ -3,3 +3,5 @@ module(
     version = "3.11.3",
     compatibility_level = 1,
 )
+
+bazel_dep(name = "rules_cc", version = "0.2.17")
""",
}


def main() -> int:
    if len(sys.argv) > 2:
        print("Usage: prepare_bazel_patches.py [project-root]", file=sys.stderr)
        return 2

    root = (
        Path(sys.argv[1]).resolve()
        if len(sys.argv) == 2
        else Path(__file__).resolve().parents[1]
    )
    if not root.is_dir():
        print(f"ERROR: Bazel patch output directory does not exist: {root}", file=sys.stderr)
        return 1

    for filename, contents in PATCHES.items():
        (root / filename).write_bytes(contents.encode("utf-8"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
