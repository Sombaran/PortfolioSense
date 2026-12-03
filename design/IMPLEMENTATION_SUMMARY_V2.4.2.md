# Implementation Summary v2.4.2

## Root cause and fix

The Bazel module overrides depend on two local patch files. Ignoring those
files is desirable so they are not uploaded to GitHub, but a clean checkout
then needs a reliable way to recreate them before Bazel loads the module.
`tools/prepare_bazel_patches.py` now materializes both ignored files. The
Windows and Linux Bazel build scripts invoke the generator before the Bazel
command, while `.gitignore` continues to ignore every `*.patch` file.

The Windows build script also previously rejected any Bazel invocation while
the app executable was running, including a normal incremental build that
might not need to replace it. The process guard is now limited to destructive
`--rebuild` operations. The build never kills the running app. If an
incremental link needs to replace a locked executable, close the app and retry.
Application analysis and its existing two-article evidence threshold remain
unchanged.

Aligned CMake, Conan, Bazel, browser, and documentation metadata to patch
version `2.4.2`.

## Compatibility, security, and login-popup note

This is build-only behavior; Stock API requests, credentials, endpoints, and
authentication are unchanged. Existing authenticated, server-side,
read-only Stock API access remains in place. The post-login popup summarizes
the local patch generation and safer Windows build flow. Dashboard login is
separate from Upstox OAuth.

## Tests

Added regression coverage for generating both compatibility patches in a
temporary directory and for keeping the generated files ignored. Updated the
Windows build regression to ensure the running-process guard applies only to
the explicit destructive rebuild path.
