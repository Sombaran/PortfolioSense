# Release Notes v2.4.6

## Single-stock Deeper Analysis identity

Single-stock analysis now carries the matched live holding's company name
alongside its symbol when preparing Python input. The popup uses the same
shared CSV-escaping helper as batch Deeper Analysis, so names containing
commas or quotes remain valid CSV values.

Python's existing company-name-plus-symbol queries, four-symbol batch
concurrency, per-symbol 15-minute publication-time cache, and distinction
between `No recent news` and `Neutral news` are unchanged. No additional
Stock API requests are made and credentials remain server-side. The post-login
popup summarizes the fix; dashboard login is separate from Upstox OAuth.
