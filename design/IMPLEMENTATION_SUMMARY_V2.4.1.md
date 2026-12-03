# Implementation Summary v2.4.1

## Root cause and fix

`MODULE.bazel` applies two local patches to GoogleTest and nlohmann_json, and
the Windows Bazel build script checks for both files before building. The
patches were listed in `.gitignore` and removed from version control, leaving
every clean checkout without required Bazel inputs. The launcher then failed
with a missing `googletest_bazel9.patch` error before Bazel could resolve the
dependencies.

Restored both Bazel 9 compatibility patches and removed their explicit ignore
rules while retaining the general ignore rule for other `*.patch` files. Added
regression assertions that both required patch files exist, are exported by
the root Bazel package, and are referenced by the module overrides. Aligned
CMake, Conan, Bazel, and documentation metadata to patch version `2.4.1`.

## Compatibility and security

This fixes the packaging/build failure without changing the app's runtime
behavior. No Stock API requests, URL configuration, authentication, token
handling, or external data processing changed. Existing authenticated,
server-side, read-only Stock API access remains in place. The existing
two-article evidence threshold and `display_label` categories are unchanged.

## Versioning and login-popup note

The post-login popup summarizes the Windows Bazel compatibility patch
restoration and notes that Stock API behavior is unchanged. Dashboard login is
separate from Upstox OAuth.

## Tests

Added regression checks to ensure both Bazel patch files remain present,
exported from `BUILD.bazel`, and referenced from `MODULE.bazel`. Existing
version-alignment tests also validate the `2.4.1` patch release.

**Superseded in v2.4.2:** compatibility patch files are generated locally
before Bazel builds and remain ignored; they are not required in GitHub.
