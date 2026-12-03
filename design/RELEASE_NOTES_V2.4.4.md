# Release Notes v2.4.4

## Windows Bazel builds with a legacy running application

The Windows build now detects when a running application is still using
`bazel-bin/portfolio_health.exe`, as can happen with a session launched before
the temporary-runtime-copy change. In that case, it starts Bazel with a fresh
local `--output_user_root`, so linking and explicit rebuilds no longer attempt
to delete the locked executable. The running app is left untouched. Builds
without a locked output continue using the normal Bazel cache.

Bazel 9 compatibility patch inputs are generated locally; generated `*.patch` files remain ignored and are not uploaded to GitHub.

Deeper Analysis categories continue to use Python `display_label`, including
**Positive signal - review**, and directional labels retain the two-article
evidence threshold. Stock API requests remain authenticated, server-side, and
read-only; endpoints, credentials, and request behavior are unchanged. The
post-login popup summarizes the fix; dashboard login is separate from Upstox
OAuth.
