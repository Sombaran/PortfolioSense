# Release Notes v2.4.0

## Deeper Analysis identity and throughput

Deeper Analysis now passes each holding's company name alongside its NSE
symbol. CSV fields are quoted and embedded quotes escaped before Python reads
the input. Python searches for both the company name and symbol and fetches
news for up to four symbols concurrently, preserving result order and keeping
sentiment inference unchanged.

Article results are cached per symbol using publication timestamps. The
15-minute cache avoids repeating unchanged provider requests; after expiry,
supported providers receive the latest cached publication time as a cutoff,
and new stories are merged with cached articles without losing distinct
publications. A changed company name or query suffix invalidates the cached
identity. `No recent news` remains distinct from `Neutral news`.

The saved Upstox and fresh Python scorers, their comparison, the two-article
evidence floor, advisory display labels, and SST-2 model are unchanged. Cache
data stays in the user's local cache directory and contains no API credentials.
The dashboard still groups category chips by `display_label`, including
**Positive signal - review** and **Risk alert - review**.
Stock API requests remain authenticated, server-side, and read-only; provider
timeouts and existing endpoint configuration are unchanged.

This minor release applies to Windows and Linux. The post-login popup
summarizes the change and clarifies that dashboard login is separate from
Upstox OAuth.
