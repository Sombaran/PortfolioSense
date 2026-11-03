# Release Notes v2.0.79

## Cross-platform C++ diagnostics

Added a dependency-free C++17 logger shared by the Windows, Linux, and macOS
builds. It emits timestamped `debug`, `info`, `warning`, and `error` entries to
stderr; set `FOLIO_LOG_LEVEL` to choose the minimum level. The default is
`info`. Debug output can be enabled when diagnosing requests, portfolio input,
the web server, and background market-feed activity.

Logging does not change stdout output, so CLI JSON and raw-data output remain
usable in scripts. Credentials, login codes, authorization headers, and raw
Stock API response bodies are not logged. The existing per-user web log
capture continues to record the application's stdout and stderr. The release
summary is included in the post-login popup.

## Validation

- Build and run the focused C++ and Python regression tests.
- Confirm CMake and Bazel version metadata agree with `2.0.79`.
- Run `git diff --check`.
