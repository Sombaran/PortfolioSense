# Implementation Summary v2.4.7

## Root cause and fix

The Deeper Analysis chips were already grouped by Python `display_label`, but
the Review now and Risk review cards counted only per-stock actions such as
Buy / review and Sell / review. Those actions intentionally require agreement
between saved and fresh signals, so disagreement or missing saved evidence
could leave the headline signal counts at zero while signal chips showed
positive or risk labels.

The summary cards now use the same validated display-label counts as the chips:
positive labels feed Review now, risk labels feed Risk review, and Hold / wait
is the remaining stock count. Per-stock action decisions and their agreement
requirements are unchanged.

## Compatibility, security, and login-popup note

This is a display-only correction using the existing analysis response. It
adds no Stock API requests, changes no credentials or authentication, and
preserves the two-article evidence threshold and existing scoring behavior.
The post-login popup summarizes the change; dashboard login is
separate from Upstox OAuth.

## Versioning and tests

Aligned CMake, Conan, Bazel, runtime popup, and documentation metadata to patch
version `2.4.7`. Added a regression assertion that headline totals come from
`display_label` counts, not per-stock actions.
