# Implementation Summary v2.3.0

## Root cause and fix

The server already received the Python analyzer's `display_label`, but the
Deeper Analysis chip renderer grouped by the legacy `category` and
`python_recommendation` slogans (`invest more`, `going good`, and
`sell it off`). Those category values were still useful for existing
comparison logic, but they did not match the newer Python-facing review labels.

The API now includes `display_label` explicitly for each stock. The chips
group and count stocks using only that field and the supported Python labels:
Positive signal - review, Risk alert - review, Neutral news, Neutral news -
evidence limited, and No recent news. Unknown or missing labels are grouped
under Neutral news, and all rendered chip labels continue through the existing
HTML escaping helper. The table's saved/fresh comparison, score agreement
logic, two-article evidence threshold, and advisory actions are unchanged.

## Compatibility and security

This is a shared C++/browser change for Windows and Linux, with no
platform-specific dependencies. It adds no Stock API request, changes no API
credential handling, and keeps Upstox access authenticated and read-only.

## Versioning and login-popup note

Aligned CMake, Conan, Bazel, and documentation metadata to minor version
`2.3.0`. The post-login popup summarizes the display-label grouping and
confirms that saved Upstox and fresh Python scoring remain separate.
Dashboard login protects the local UI and is separate from Upstox OAuth.

## Tests

Added regression checks confirming that the API exposes `display_label`, the
chips group only by that field, all Python review labels are supported, and
the release popup and version metadata are updated.
