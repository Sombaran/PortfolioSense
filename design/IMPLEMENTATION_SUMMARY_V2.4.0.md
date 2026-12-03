# Implementation Summary v2.4.0

## Root cause and fix

The C++ Deeper Analysis handoff wrote an empty `name` for every holding, so
Python could only search by NSE symbol. It then queried each symbol serially
and discarded the previous run's fetched articles, repeating provider work
after each five-minute whole-response refresh.

`Position` now retains the Upstox `company_name`, and the C++ handoff writes
the company name with the normalized symbol using CSV quoting. Python queries
both identity fields and fetches up to four symbols concurrently. Sentiment
scoring and output order remain sequential and unchanged.

Python persists an atomic, hashed per-symbol cache in the user's local cache
directory. A matching symbol, normalized company name, and query suffix reuses
the cached articles for 15 minutes. On refresh, article publication times
provide an incremental cutoff for NewsAPI, GNews, and Google News RSS where
supported; distinct articles are merged by publication time and URL/title.
The cache is bounded to 100 articles per symbol and 30 days of dated news.
Changing the company name or query suffix prevents reuse of the old identity.
Empty results remain empty and continue to display as `No recent news`, not
`Neutral news`.

## Compatibility and security

The implementation is platform-neutral across Linux and Windows. Cache data
contains public news metadata only, not provider keys, Stock API tokens, raw
broker responses, or request headers. POSIX cache directories and temporary
files use owner-only permissions; atomic replacement prevents partial cache
files. Provider requests retain their existing HTTPS endpoints and timeouts.
Upstox access remains authenticated, server-side, and read-only; no shell
commands or new Stock API requests were introduced.

The v2.3.0 display-label chip behavior is preserved. Saved Upstox and fresh
Python scoring remain separate, as do the two-article evidence threshold,
advisory labels, and SST-2 model.

## Versioning and login-popup note

Aligned CMake, Conan, Bazel, and documentation metadata to minor version
`2.4.0`. The post-login popup summarizes company-name queries, bounded
parallel fetching, and per-symbol caching. Dashboard login is separate from Upstox OAuth.

## Tests

Added Python regression coverage for company-name-plus-symbol queries,
published-time provider cutoffs, cache reuse, changed-name invalidation,
timestamp-based article merging, no-news versus neutral labels, and bounded
parallel fetching. Existing display-label and cross-platform behavior checks
remain in place.
