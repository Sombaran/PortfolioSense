# Implementation Summary v2.0.80

## Root cause and fix

The C++ client previously copied `UPSTOX_ACCESS_TOKEN` once at startup, so
editing `~/.upstox.env` did not update requests made by the already-running
dashboard. The browser's local login only gates access to the UI; it is not an
Upstox OAuth flow and cannot renew an expired broker token.

On Linux/macOS, authenticated API requests now read the token assignment from
the configured private environment file. Reload is enabled only when the file
is a regular file owned by the current user, has exact mode `0600`, and its
initial token matches the startup token. File contents are parsed as data,
with a restricted bearer-token character set; shell content is never executed.
Invalid or temporarily unavailable updates are logged without disclosing
credentials and leave the last valid token in use. Fresh inherited environment
credentials continue to win over an older file.

After obtaining a replacement token from Upstox, update `UPSTOX_ACCESS_TOKEN`
in `~/.upstox.env` and use **Refresh**. Windows users must restart the
dashboard. Token generation and automatic OAuth renewal remain outside the
application.

## Safety and compatibility

- Tokens remain server-side; HTTP requests continue to target the trusted
  Upstox HTTPS API and remain read-only.
- The file is opened without following symlinks, and requires user ownership,
  regular-file type, exact `0600` permissions, and a bounded size.
- The login popup and stale-token error explain the recovery steps and clarify
  that dashboard login is separate from broker authentication.
- No request retries with different credentials and no token is logged.

## Tests and versioning

Added C++ regression coverage for reading a valid private token assignment,
rejecting shell expressions and group-readable files, and aligned release
version `2.0.80` across CMake, Conan, Bazel, README, design documentation, and
the post-login popup.
