# Implementation Summary v2.1.0

## Root cause and fix

The live-quote updater recalculated Day P&L after each quote using
`Number(item.day_change || 0)`. When the quote omitted a usable close price and
the holdings row also omitted `day_change`, the fallback treated missing data
as zero. The score card's Day P&L was also being overwritten with this
independent browser aggregate, despite the grade and component values coming
from the canonical server-side positions snapshot. The quote calculation
additionally omitted the position multiplier.

The updater now refreshes the standalone metric only when all holdings have a
valid quote-based delta or a valid snapshot `day_change`; incomplete updates
leave the last complete value untouched. Valid quote deltas include the
position multiplier. Initial rendering uses the canonical health snapshot
when available, otherwise calculates only from complete inputs and displays
Unavailable instead of fabricating zero. The score card keeps its snapshot
Day P&L and is no longer modified by live quote updates.

## Compatibility and security

The live quote feed, authenticated server endpoints, polling, visibility
control, and Stock API requests remain unchanged. The fix is in shared
cross-platform C++/browser code and introduces no Windows- or
Linux-specific dependencies. No credentials or raw provider payloads are
added to the client.

## Versioning and login-popup note

Aligned CMake, Conan, Bazel, and both READMEs to minor version `2.1.0`.
Added release notes and a post-login release popup addendum describing the
stable Day P&L behavior and confirming that dashboard login protects the local
UI separately from Upstox OAuth.

## Tests

Added regression assertions for preserving the last complete Day P&L when live
quote inputs are incomplete, multiplier-aware quote calculations, canonical
snapshot display, and v2.1.0 version/popup metadata.
