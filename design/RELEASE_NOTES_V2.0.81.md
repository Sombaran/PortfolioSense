# Release Notes v2.0.81

## Cross-platform Bazel package loading

Fixed Linux/macOS Bazel builds failing during package loading when the
Windows-only staged vcpkg curl import library and headers were not present.
The curl globs now allow an empty match on platforms where that optional
Windows dependency is unused. Windows builds continue to consume the staged
WSS-enabled libcurl files. The shared POSIX adapter include is also declared
as a Bazel target input, so it is available inside Bazel's Linux/macOS build
sandbox.

The change is limited to build inputs. Stock API credentials remain
server-side, and requests remain authenticated and read-only. The post-login popup
summarizes the fix and clarifies that the dashboard login protects the local
UI; it is not Upstox OAuth.

## Version and verification

Aligned CMake, Conan, Bazel, README, design documentation, and the runtime
version on semantic version `2.0.81`. Added regression assertions for version
alignment and optional Windows-only curl globs.
