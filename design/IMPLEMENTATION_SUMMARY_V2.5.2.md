# Implementation Summary v2.5.2

## Root-cause fix

The Windows linker reported `Permission denied` because `portfolio_health.exe`
or `libportfolio_health_core.dll` remained locked by a running dashboard
instance. The launcher now stages CMake applications and their shared library
into private runtime copies, while a process-aware PowerShell check redirects
CMake and existing Bazel builds to isolated output paths when in-place binaries
are active.

## Security and compatibility

Runtime copies stay under the current user's local application-data directory,
are removed after launch, and do not contain broker credentials. Existing
read-only Stock API behavior, login sessions, offline data, and CLI modes remain
unchanged. The post-login popup is versioned at `2.5.2`; dashboard login is
separate from Upstox OAuth.

## Windows compiler fix

`UpstoxClient.cpp` formats the India-market date with `std::ostringstream`.
Including `<sstream>` directly provides the stream declaration and its
insertion operators, preventing MSVC's cascading `std::put_time` overload
diagnostic during the Windows build.

The login popup and its version remain unchanged; this compile fix does not
alter dashboard login or Upstox authentication behavior.

## Tests

Release metadata, popup text, and Windows launcher/build isolation statements
are covered by source-level Python regression tests. C++ security behavior is
unchanged.
