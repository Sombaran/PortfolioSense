# Release Notes v2.4.3

## Windows Bazel builds while the dashboard is running

The Windows launcher now copies Bazel's built executable to a unique,
temporary path under the user's local application data directory and runs that
copy. The executable under `bazel-bin` is therefore no longer held open by the
running dashboard; Bazel can relink it during an incremental build or remove
its output during `--rebuild`. Each temporary copy is removed after its
process exits. The launcher does not terminate an existing application.
Bazel 9 compatibility patch inputs are generated locally; generated `*.patch` files remain ignored and are not uploaded to GitHub. The build remains native to Windows and keeps the existing curl, dashboard login, and server-side API configuration.

Deeper Analysis categories continue to use Python `display_label`, including
**Positive signal - review**, and directional labels retain the two-article
evidence threshold. Stock API requests remain authenticated, server-side, and
read-only; no endpoints, credentials, or request behavior changed. The
post-login popup summarizes the fix; dashboard login is separate from Upstox
OAuth.
