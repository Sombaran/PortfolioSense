# Implementation Summary v2.0.81

## Root cause and fix

`BUILD.bazel` declared the Windows vcpkg libcurl import library and headers
using `glob()` with its default `allow_empty = False`. Bazel evaluates these
globs while loading the package, before platform-specific dependency selection,
so Linux/macOS builds failed when the ignored `build_support/vcpkg_curl`
staging directory did not exist. The package-load failure also caused the
reported `//:portfolio_health` target-not-found error.

Both Windows-only curl globs now set `allow_empty = True`. Windows builds still
use the staged headers and import library, while platforms that do not need
them can load the package without creating placeholder files or directories.

After package loading succeeded, Bazel's sandbox exposed a second missing
declared input: Linux and macOS platform adapters include the shared
`adapters/posix/PlatformAdapter.inc` implementation. It is now listed in the
core library's headers, making the file available to sandboxed compilation.

## Compatibility and security

- Windows' existing WSS-enabled vcpkg curl staging and linking path is
  unchanged.
- No Stock API request, authentication, or credential-handling behavior was
  changed. Requests remain server-side, authenticated, and read-only.
- The post-login popup summarizes the fix and notes that dashboard login
  protects the local UI; it is not an Upstox OAuth flow.

## Versioning and tests

Aligned release version `2.0.81` across CMake, Conan, Bazel, the README,
design documentation, and runtime UI/CLI version metadata. Added regression
assertions for the optional globs, release docs, and version alignment.
