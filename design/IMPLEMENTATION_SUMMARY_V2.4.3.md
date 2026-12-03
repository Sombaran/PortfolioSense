# Implementation Summary v2.4.3

## Root cause and fix

Windows locks a running executable against deletion. Bazel links the
application directly to `bazel-bin/portfolio_health.exe`, and the Windows
launcher previously ran that exact file. When the dashboard remained open,
the next Bazel link could not replace the output and failed with
`Permission denied`.

The Bazel branch of `run.bat` now copies the built executable to a unique
per-launch path under `%LOCALAPPDATA%\PortfolioSense\runtime` and runs the
copy. The running process no longer holds the Bazel output open, so normal
incremental builds and explicit rebuilds can update or clean Bazel outputs.
After the application exits, the launcher removes only its own staged
executable. The build never kills the running app. The CMake launcher and the
Bazel build target remain unchanged.

## Compatibility, security, and login-popup note

The temporary executable uses the existing project working directory and
curl runtime `PATH`; dashboard config and API credentials remain in their
existing locations. No Stock API requests, endpoints, authentication, or
token handling changed. Stock API requests remain authenticated,
server-side, and read-only. Deeper Analysis still uses `display_label` and
the two-article evidence threshold. The post-login popup summarizes the
Windows build fix; dashboard login is separate from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, and documentation metadata to
patch version `2.4.3`. Regression checks verify that the launcher stages a
unique runtime executable and removes it after the process returns.
