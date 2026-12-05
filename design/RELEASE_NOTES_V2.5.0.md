# Release Notes v2.5.0

## Holdings-based technical indicators

The Deeper Analysis indicator panel now selects a current holding and fetches
its daily candles from the Upstox v3 historical-candle API on demand. RSI uses
chronological candle closes, and MACD now uses EMA(12), EMA(26), and a proper
EMA(9) signal line; the histogram is the difference between the MACD and
signal lines.

When the provider returns fewer than `max(34, RSI period + 1)` valid daily
candles, the panel reports **WAIT** and shows the observed/required counts
instead of a fabricated indicator. The existing OHLC quote endpoint remains a
snapshot API; historical candles are requested through the dedicated
historical endpoint.

History is fetched only after a user selects one holding and requests
indicators. The server accepts only a symbol present in the authenticated
holdings snapshot, validates its instrument key and provider candle values, and
keeps API credentials server-side. Historical Stock API requests are limited
to the selected holding; no batch history fetch is made. Existing quote,
holdings, news, and read-only behavior remain unchanged. The post-login popup
summarizes the fix; dashboard login is separate from Upstox OAuth.
