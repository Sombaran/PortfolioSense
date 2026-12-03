# Implementation Summary v2.2.0

## Root cause and fix

The dashboard considered an empty successful short-term positions response a
valid health-score input. Since long-term holdings are returned by a separate
Upstox endpoint, the score's Day P&L could be serialized as zero even while
holdings were present. Short-term responses may also include only closed rows.
In addition, the holdings parser discarded Upstox's documented `day_change`
value, and the UI enrichment overwrote it with a close-price-derived value.

The health grade still uses short-term positions when present and falls back
to the already-fetched long-term holdings only when that list is empty. The
standalone Overview Day P&L is calculated from holdings; the health card uses
holdings for its separate Day P&L when short-term rows have no open quantities
or lack usable daily price data. `day_change` is parsed as a finite numeric
value (including numeric strings) and supplies the Day P&L calculation when
price-delta inputs are flat or missing. Missing price data is represented as
unavailable in the health API and UI; it is not silently converted into a
displayed zero. Empty position and holdings results no longer produce a
fabricated health score. The grade formula and component weights are unchanged.

## Compatibility and security

This fix uses the existing authenticated holdings and positions responses;
it adds no Stock API request or browser exposure of provider credentials.
The API remains read-only. The implementation uses shared C++ and dashboard
code for both Windows and Linux and introduces no platform-specific
dependencies.

## Versioning and login-popup note

Aligned CMake, Conan, Bazel, and documentation metadata to minor version
`2.2.0`. The post-login popup summarizes the holdings fallback, broker
day-change handling, and unavailable-data behavior. Dashboard login protects
the local UI and is separate from Upstox OAuth.

## Tests

Added C++ regression coverage for broker-reported day changes, flat and missing
close prices, multiplier-aware values, and missing-input behavior. Python
source-level regression checks cover holdings fallback selection, unavailable
Day P&L serialization, v2.2.0 metadata, and the popup summary.
