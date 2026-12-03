# Implementation Summary v2.0.84

## Root cause and fix

The terminal health report used `folio::analyze` and showed the score
components, but the Overview only used its holdings payload and calculated
Day P&L in browser code. It therefore had no canonical grade breakdown and
could not faithfully reproduce the score, which also uses realized P&L,
position multipliers, and symbol-level concentration.

Added an authenticated `/api/health` response to the existing portfolio
snapshot. The server serializes the result of the existing C++ analysis over
the snapshot's parsed live positions; it does not duplicate the formula in
JavaScript or make another upstream request. Overview displays the grade,
P&L points and raw return (with the ±25% scoring clip explained), win-rate
points and rate, diversification points, and Day P&L explicitly marked
unscored. The existing Day P&L visibility preference also masks the value in
the breakdown.

If positions cannot be loaded or only local fallback holdings are available,
the score is reported as unavailable. Stale snapshots retain the existing
score and are marked as cached. No sector or correlation penalties are
invented. The score formula, grade thresholds, existing holdings view, and
read-only Stock API behavior are unchanged.

## Security and platform compatibility

`/api/health` follows the existing authenticated, loopback dashboard route and
only returns computed portfolio metrics. API credentials and upstream
responses are not sent to browser code. The implementation uses shared C++ and
browser code for Windows and Linux; it introduces no platform-specific
dependencies and no additional Stock API requests.

## Versioning and login-popup note

Aligned CMake, Conan, Bazel, and both READMEs to semantic version `2.0.84`.
Added versioned release notes and a post-login release popup addendum. The popup
summarizes the component breakdown, unavailable sector/correlation inputs,
read-only API boundary, and clarifies that dashboard login is separate from
Upstox OAuth.

## Tests

Added focused regression assertions for the canonical health endpoint, the
Overview breakdown and unavailable state, Day P&L masking, and release/version
metadata. Existing C++ portfolio-health tests continue to validate the
underlying component formula.
