# Implementation Summary v2.5.1

## UI improvement

The previous indicator result was a single inline sentence, making RSI state,
MACD direction, and the three MACD values difficult to distinguish. Results
now use separate RSI and MACD cards, labeled state badges, and distinct
readouts for MACD, signal, and histogram. RSI classifications and MACD
directions use an allowlisted set of labels and CSS states; the label is always
shown alongside color; color is not the only signal.

Insufficient history retains a prominent `WAIT` badge and explanatory count.
Loading and error states have their own visual treatment, and the request
button is disabled during a fetch to prevent duplicate concurrent history
requests. Calculation, thresholds, candle sourcing, and the legacy RSI route
are unchanged.

## Compatibility, accessibility, and login-popup note

The results continue to use an `aria-live` status region, escape provider
strings before rendering, and describe indicators as review context rather
than trade instructions. Existing authenticated, server-side Stock API access
and portfolio workflows are unchanged.

The post-login popup summarizes the view update; dashboard login is separate
from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, README, and design metadata to patch
version `2.5.1`. Added source-level regression checks for visual state labels,
WAIT presentation, live status accessibility, and request de-duplication.
