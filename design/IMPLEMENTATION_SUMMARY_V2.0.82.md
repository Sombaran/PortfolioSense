# Implementation Summary v2.0.82

## Root cause and fix

The Overview and live-quote refresh paths formatted Day P&L with
`maximumFractionDigits: 0`, rounding away fractional currency values. Both
paths now format the value with `minimumFractionDigits: 2` and
`maximumFractionDigits: 2`, so a value such as 6741 displays as `6,741.00`
and fractional values retain their cents/paise precision.

## Compatibility and security

- The change affects display formatting only; the Day P&L calculation is
  unchanged.
- Metric masking and visibility preferences are unchanged.
- No Stock API requests, credentials, or authentication behavior changed.
  Upstox access remains authenticated, server-side, and read-only.
- The post-login popup summarizes the fix.

## Versioning and tests

Aligned the release version to `2.0.82` across CMake, Conan, Bazel, the
runtime build metadata, and both READMEs. Added regression assertions for
two-decimal formatting in both Day P&L rendering paths and versioned release
documentation.
