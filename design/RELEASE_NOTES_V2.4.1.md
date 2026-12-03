# Release Notes v2.4.1

## Windows Bazel build fix

Restored the tracked Bazel 9 compatibility patch files required by the
GoogleTest and nlohmann_json module overrides. The files had been explicitly
ignored by Git, so clean checkouts lacked dependencies required by the Bazel
module and Windows build script. Bazel builds now have the patch inputs needed
to resolve those dependencies.

The patches keep the external dependencies compatible with Bazel 9 by loading
their C++ rules from `rules_cc`. CMake, Conan, Bazel, and runtime version
metadata are aligned at `2.4.1`.

No Stock API behavior, endpoints, credentials, authentication, or application
features changed. Stock API requests remain authenticated, server-side, and
read-only. Existing Deeper Analysis category chips still use `display_label`,
including **Positive signal - review**, and retain the two-article evidence
threshold. The post-login popup summarizes the fix; dashboard login is
separate from Upstox OAuth.
