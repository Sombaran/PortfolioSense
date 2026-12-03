# Release Notes v2.2.0

## Holdings-backed Day P&L

The Overview health snapshot now falls back to long-term holdings when the
short-term positions endpoint is empty. The health card's separate Day P&L
also uses holdings when short-term rows have no open quantities or lack usable
price data. Upstox's documented `day_change` field is parsed and used when
close-price values are flat or unavailable, so Overview does not inherit a
false zero from empty, closed-only, or incomplete positions data.

If holdings/positions do not contain enough price data to calculate Day P&L,
the affected Overview display shows **Unavailable** rather than treating missing inputs as zero.
An account with no returned positions or holdings also no longer receives a
success-shaped empty health score. The health-score formula is unchanged.

The change is shared by Windows and Linux code paths. It adds no Stock API requests,
does not change credential handling, and keeps API access authenticated and
read-only. The post-login popup summarizes the fix;
dashboard login remains separate from Upstox OAuth.
