# Implementation Summary v2.4.4

## Root cause and fix

The v2.4.3 launcher stages newly launched Windows applications outside
`bazel-bin`, but an app already running from `bazel-bin` continues to lock
`portfolio_health.exe`. Bazel then fails while deleting the output before
linking, with Windows `Permission denied`.

Before a Windows Bazel build, `tools/select_bazel_output_root.ps1` checks
whether the running application path matches the Bazel output executable. If
locked, `buildCode.bat` creates a unique local Bazel output root and passes it
to both build and test commands. A fresh root is already clean, so the script
skips `bazel clean --expunge` for that run. Existing sessions are never
terminated. Without a lock, existing Bazel cache and rebuild behavior is
preserved.

## Compatibility, security, and login-popup note

Bazel 9 patch inputs are generated locally and remain ignored by Git; no
`*.patch` files need to be uploaded. The app keeps its existing working
directory, curl setup, configuration, and server-side API behavior. Stock API
requests remain authenticated and read-only; Deeper Analysis still uses
`display_label` and the two-article evidence threshold. The post-login popup
summarizes the build fallback. Dashboard login is separate from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, and documentation metadata to
patch version `2.4.4`. Added regression checks for locked-output detection,
alternate Bazel roots, local ignored patch generation, and launcher staging.
