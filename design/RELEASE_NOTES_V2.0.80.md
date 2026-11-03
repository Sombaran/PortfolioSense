# Release Notes v2.0.80

## Live recovery after token expiry

The Linux/macOS dashboard now reloads a replacement Upstox access token from
the protected `~/.upstox.env` file while it is running. After obtaining a new
token through Upstox OAuth, replace the `UPSTOX_ACCESS_TOKEN` assignment
(keeping file mode `0600`) and click **Refresh**. The C++ server reads the file
as data; it never evaluates shell content or sends the token to browser code.

The existing environment token remains authoritative when it differs from the
file at startup. Windows users must restart the dashboard after token
rotation. The dashboard login code protects the local UI; it is not Upstox
OAuth and does not renew broker credentials. Automatic token renewal is not
implemented.

## Version and verification

Aligned CMake, Conan, Bazel, README, design index, and the post-login popup on
semantic version `2.0.80`. Added regression coverage for protected file
permissions, accepted token assignments, and rejected shell expressions.
