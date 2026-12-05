# Release Notes v2.5.2

## Safer Windows builds

Windows CMake and Bazel builds no longer rely on overwriting an executable that
may still be running. When the normal CMake/Bazel output is locked, builds use
an isolated output directory. Windows launchers stage executable and CMake DLL
copies into private temporary runtime directories.

No credentials or Stock API requests were added. The post-login popup summarizes
the fix; dashboard login is separate from Upstox OAuth.
