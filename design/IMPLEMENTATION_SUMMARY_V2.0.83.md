# Implementation Summary v2.0.83

## Changes

- **Signal generation:** scores normalize over available valid inputs; typed
  batch inputs replace unsafe `void*` handling for new callers. Invalid prices
  return `WAIT`. Unavailable forecast fields are no longer filled with
  fabricated targets or holding periods. The legacy overload remains
  deprecated for source compatibility.
- **News analysis:** duplicate titles/URLs are removed and at least two unique
  articles are required before presenting a directional label. Results expose
  article count, score, label, scorer, and available publishers; wording is
  explicitly advisory.
- **Health reporting:** preserves the existing formula and displays its
  available components with a note about heuristic limitations and unavailable
  sector/correlation data.
- **Paper-signal history:** records fresh Upstox-news recommendation metadata
  locally with 90-day retention, a 50,000-record cap, and six-hour duplicate
  suppression. The log excludes tokens, article text, and raw API bodies.
- **Release contract:** aligned the version metadata to `2.0.83` and added
  versioned release documentation and a post-login release-popup addendum.

## Storage and compatibility

On Linux/macOS, paper-signal history uses
`$XDG_STATE_HOME/PortfolioSense/paper-signals.jsonl`, or
`$HOME/.local/state/PortfolioSense/paper-signals.jsonl`. POSIX directory and
file permissions are restricted to the current user, and updates use atomic
replacement. On Windows the path is
`%LOCALAPPDATA%\PortfolioSense\paper-signals.jsonl`; it relies on the
profile directory's inherited ACL. If `LOCALAPPDATA` is missing, logging
warns and is skipped. Logging errors do not prevent dashboard snapshots.

The changes do not add broker write access, external logging, or a new Stock
API request. Signal fields and the old batch overload remain source-compatible;
the typed interface is preferred.

## Not included

- Trained ML inference, financial forecasting, or fabricated price targets
- Sector classifications, correlation analysis, or historical holdings-candle
  data not present in the existing inputs
- Realized-return evaluation, backtesting, or a claim that advisory signals
  predict future performance
- Windows token-file reload; restart remains necessary after token rotation

## Login-popup note

The post-login release popup highlights the two-unique-article threshold,
visible advisory evidence, valid-input signal scoring, unchanged heuristic
health score with component breakdown, and local 90-day paper-signal metadata.
It also states that Windows token rotation still requires a restart.

## Tests

Added focused C++ tests for signal input normalization, health-score component
reporting, and paper-log behavior. Added Python tests for duplicate removal,
the evidence threshold, and the returned evidence fields. Run the tests on
Windows as well as Linux before treating cross-platform runtime validation as
complete.
