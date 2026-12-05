# Implementation Summary v2.4.6

## Root cause and fix

The batch Deeper Analysis path already wrote each holding's company name and
symbol as CSV-escaped fields. The single-stock popup's `stockAnalysis()`
path instead wrote the symbol followed by an empty name field, preventing
Python from using its existing company-name-plus-symbol query for that
analysis.

The popup now captures `companyName` from the matched live holding and writes
the name and symbol using the CSV field writer shared with batch analysis.
This keeps quoting and escaping consistent without changing Python's
query, concurrency, or cache implementation.

## Compatibility, security, and login-popup note

No new Stock API calls were added; the handler reuses the already-fetched live
holding identity. User-provided company names are serialized as escaped CSV
data, and Python continues to be invoked through the existing argument-array
process interface. Existing API credentials remain server-side. The
two-article evidence threshold, news-label distinctions, batch throughput, and
15-minute publication-time cache are unchanged. The post-login popup
summarizes the fix; dashboard login is separate from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, and documentation metadata to patch
version `2.4.6`. Added regression coverage for forwarding the matched company
name, the shared CSV-escaped writer, and the popup release note.
