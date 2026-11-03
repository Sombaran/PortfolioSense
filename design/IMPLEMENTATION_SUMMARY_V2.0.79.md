# Implementation Summary v2.0.79

## Changes

- Added a shared C++17 logger with timestamped debug, info, warning, and error
  levels. It uses standard C++ synchronization and output, with platform-safe
  local-time formatting and no logging dependency.
- Added `FOLIO_LOG_LEVEL` selection (`debug`, `info`, `warning`, or `error`).
  The default is `info`; unsupported values leave the default in place and
  produce a warning.
- Added diagnostics for HTTP transport/status failures, portfolio input,
  Upstox response parsing, web-server startup and login events, the market
  feed, and background task failures. Logs are serialized and control
  characters in messages are normalized to prevent forged log lines.
- Added the v2.0.79 release summary to the existing post-login popup chain.
- Aligned CMake, Conan, Bazel, and documentation on version `2.0.79`.
- Added C++ tests for severity filtering, level parsing, and multiline
  sanitization; updated release-version regression coverage.

## Compatibility and security

Logs go to stderr, preserving stdout for CLI reports, JSON, and raw payloads.
HTTP logging reports approved-host transport status only; it does not print
URLs, Authorization headers, access tokens, login codes, or raw API bodies. TLS verification,
trusted Upstox host checks, authenticated read-only request behavior, web
session handling, and Windows/Linux platform adapters are unchanged.

The existing web launchers continue capturing stdout and stderr in their
private per-user log files.

## Validation

Run the C++ test target and project Python regression tests, then check
`git diff --check`.
