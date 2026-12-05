# Implementation Summary v2.4.5

## Root cause and fix

Deeper Analysis had been updated to group its visible chips by Python
`display_label`, but the server still built its category counts and evidence
table Category from internal recommendation phrases. Its category ordering and
a legacy injected script also retained those old phrases, so the chips and
evidence could disagree.

The server now allowlists the five supported display labels and uses the
validated label for the row's `category`, category counts, category stocks,
and response order. Internal recommendation normalization remains unchanged
for scoring and action decisions. The legacy script uses the same fixed label
set and DOM `textContent` for dynamic values, keeping untrusted content out of
HTML markup.

## Compatibility, security, and login-popup note

The saved-news comparison, two-article evidence threshold, and existing
authenticated, read-only Stock API boundary are unchanged. No additional Stock
API requests or credential exposure were introduced. The post-login popup
summarizes this correction. Dashboard login is separate from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, and documentation metadata to patch
version `2.4.5`. Updated the C++ category-order regression test and added
coverage for the server category mapping, popup note, and safe legacy rendering.
