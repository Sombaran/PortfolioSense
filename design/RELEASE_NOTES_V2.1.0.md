# Release Notes v2.1.0

## Stable Day P&L updates

Incomplete live quotes no longer cause Overview Day P&L to jump to zero. A
stream update replaces the standalone Day P&L only when every holding has a
valid quote delta or a valid snapshot fallback; otherwise the last complete
value remains visible. Quote-based calculations now include the position
multiplier.

The health-score Day P&L stays tied to the same canonical position snapshot as
the grade and its components. A partial client-side live-quote calculation no
longer overwrites that snapshot value. If initial data is incomplete and no
canonical health value is available, the standalone metric displays
Unavailable rather than assuming zero.

The change is shared by Windows and Linux builds, adds no Stock API request,
and does not change credential handling. The post-login popup summarizes the
fix. Dashboard login is separate from Upstox OAuth.
