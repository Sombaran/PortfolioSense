# Release Notes v2.3.0

## News scoring category labels

Deeper Analysis category chips now group stocks by the Python analyzer's
`display_label`, including **Positive signal - review** and
**Risk alert - review**. Neutral, evidence-limited, and no-recent-news labels
are also represented directly.

The saved Upstox scorer and fresh Python scorer remain separate. Their
recommendations and disagreements continue to appear in the evidence table;
the chip-label fix does not replace either scorer or change the sentiment
model, two-article evidence floor, or advisory actions.

This shared dashboard change applies to Windows and Linux builds. It adds no
Stock API requests and does not change credential handling. Labels are
validated against the known display-label set and HTML-escaped before
rendering. The post-login popup summarizes the fix; dashboard login remains
separate from Upstox OAuth.
