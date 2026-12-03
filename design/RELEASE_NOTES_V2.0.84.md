# Release Notes v2.0.84

## Overview health-score breakdown

The Overview now shows the health grade and score together with its existing
P&L points, win-rate points, and diversification points. It identifies the
P&L component's ±25% clip and shows Day P&L separately as an unscored value.
Sector and correlation penalties remain excluded because those inputs are not
available.

The score formula is unchanged. The breakdown is calculated by the existing
C++ health analysis from the same authenticated positions snapshot used by the
server. If live positions are unavailable, the Overview says the score is
unavailable instead of deriving an incomplete substitute. Day P&L continues
to respect the existing Overview visibility control.

This adds no Stock API request and does not change read-only API access or
credential handling. The post-login popup summarizes the fix. Dashboard login
protects the local UI and is separate from Upstox OAuth.
