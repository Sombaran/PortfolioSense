# Implementation Summary v2.5.0

## Root cause and fix

MACD previously set its signal line equal to the latest MACD value, which
forced every histogram to zero. It now builds the chronological MACD series,
seeds and updates the standard 9-period EMA signal, then calculates the
histogram as MACD minus signal. Invalid prices and fewer than 34 closes fail
closed.

The RSI interface previously accepted manually typed prices, and the existing
OHLC quote API only returned snapshots rather than historical series. The
holdings indicator panel now selects a symbol from the live Upstox holdings
snapshot and requests validated daily history from the separate v3
historical-candle endpoint. Candles are sorted oldest first before RSI/MACD
calculation. A `WAIT` response is returned until at least
`max(34, RSI period + 1)` valid candles are present; no indicator values are
shown for insufficient history.

The legacy `/api/rsi?closes=...` route remains available for compatibility but
is no longer used by the dashboard panel.

## Compatibility, security, and login-popup note

Historical requests are authenticated server-side, limited to a single
validated holding and a 90-calendar-day daily-candle window. The selected
symbol must match the current live or last-known-good Upstox holdings snapshot;
instrument keys and OHLC values are validated before use. The browser never
receives the Upstox access token. Existing authenticated, read-only broker
behavior and unrelated dashboard workflows are unchanged.

The post-login popup summarizes the indicator fix; dashboard login is separate
from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, and documentation metadata to
minor version `2.5.0`. Added focused tests for MACD signal/histogram values,
short and invalid input, and historical-candle parsing/order/validation, plus
dashboard route and WAIT-state regression checks.
