# Release Notes v2.0.83

## Evidence-based advisory signals

- Directional Python and C++ news recommendations require at least two unique
  articles; duplicate titles and URLs are excluded.
- Deeper analysis includes the score, label, article count, scorer, and
  available publisher names. Python-facing labels are advisory, not trade
  instructions.
- Signal weights are renormalized over valid available inputs. Invalid prices
  yield `WAIT`, and unsupported price targets or holding periods are no longer
  fabricated.
- The legacy `void*` batch overload remains available but is deprecated; typed
  inputs are provided for new callers.

## Transparent health scoring and local history

The health-score formula is unchanged. The terminal report now shows its
available P&L, win-rate, and diversification components and calls out the
heuristic nature of the score, missing sector/correlation inputs, and separate
Day P&L.

Fresh live-news recommendations are recorded as metadata in a local JSONL
paper-signal history. It prunes records older than 90 days and is capped at
50,000 records. It stores no Upstox tokens, article text, or raw API responses.
This is a review log only; automated realized-outcome scoring and backtesting
are not implemented.

## Platform and API boundaries

The local history uses the user's state directory on Linux/macOS and
`%LOCALAPPDATA%` on Windows. POSIX files/directories are owner-only. Windows
uses the profile directory's inherited ACL; explicit ACL verification is not
implemented. If `LOCALAPPDATA` is unavailable, the Windows log is disabled
with a warning rather than falling back to a less predictable location.

Upstox requests remain authenticated, server-side, HTTPS-only, and read-only.
The dashboard login popup is separate from Upstox OAuth. Rotated token files
are reloaded on Linux/macOS; Windows still requires an application restart.

## Validation

Focused C++ and Python regression tests cover signal normalization, health
component reporting, paper-log retention/security behavior, article
deduplication, and the two-article threshold. Windows compilation/runtime
validation is still required on a Windows host.
