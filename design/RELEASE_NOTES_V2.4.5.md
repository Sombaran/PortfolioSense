# Release Notes v2.4.5

## Deeper Analysis category consistency

The five visible Deeper Analysis chips, API category counts, and evidence-table
Category values now use the same validated Python `display_label` values:
**Positive signal - review**, **Risk alert - review**, **Neutral news**,
**Neutral news - evidence limited**, and **No recent news**. Recommendation
phrases used internally by the scorer no longer appear as categories. The
legacy category script also limits labels to this list and inserts dynamic
content as text rather than HTML.

The existing scoring logic, two-article evidence threshold, saved-news
comparison, and authenticated, read-only Stock API behavior are unchanged.
No additional Stock API requests are made and credentials remain server-side.
The post-login popup summarizes the fix; dashboard login is separate from
Upstox OAuth.
