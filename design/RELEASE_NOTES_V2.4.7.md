# Release Notes v2.4.7

## Deeper Analysis signal totals

The Review now and Risk review totals now count stocks by the same
`display_label` values shown in the signal chips: **Positive signal - review**
and **Risk alert - review**. Hold / wait counts the remaining stocks. This
keeps the headline totals consistent with the signal categories when saved and
fresh news disagree.

Per-stock review actions still preserve the existing saved/fresh signal
agreement logic. Scoring, evidence thresholds, and authenticated, read-only
Stock API behavior are unchanged; no additional Stock API requests are made.
The post-login popup summarizes the fix; dashboard login is separate from
Upstox OAuth.
