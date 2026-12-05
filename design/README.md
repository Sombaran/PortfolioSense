# PortfolioSense — Portfolio Health Web UI and CLI

**Version:** `2.5.2`

A C++17 portfolio service with a browser UI and command-line interface. It analyzes a live Upstox account and gives you a **0–100 health score** with P&L, exposure, concentration, diversification, holdings news, and advisory sentiment signals.

### Current capability status

- **Read-only Upstox data** — holdings, positions, quotes, news, and server-side
  Market Data Feed V3 are available when a valid access token is supplied.
- **Advisory analysis** — C++ technical indicators and Python news analysis
  provide review context; generated signals are not trade instructions.
- **Evidence thresholds** — directional Python news labels require two unique
  articles; result metadata includes the scorer, article count, and publishers.
- **Paper-signal history** — fresh live-news recommendations are recorded as
  local metadata for later evaluation; this is not a backtest or a performance
  guarantee.
- **Transparent scoring** — the Overview and health report show the existing
  heuristic components, the ±25% P&L clip, and separate Day P&L; unavailable
  sector/correlation inputs are not treated as penalties.
- **No live order execution** — order placement, cancellation, lookup, and 2FA
  are not implemented. Simulations fail closed when required exposure data is
  unavailable.
- **No ML inference or external notification delivery** — model prediction and
  webhook/Firebase/email/SMS stubs report unavailable instead of success.
- **External token setup** — obtain the Upstox token through its OAuth flow;
  the dashboard can securely reload a rotated token from its private
  environment file on Linux/macOS, but does not implement OAuth callback or
  automatic token renewal.

The historical v2.0.0 notes below describe the original planned/released scope;
the current capability status above takes precedence where they differ.

### Project characteristics

- **Stream live holdings quotes** through the server-side Upstox V3 WebSocket
- **Process data in C++/Python** with technical indicators and advisory analysis
- **Generate review context** with sentiment overlays and portfolio risk metrics
- **Serve a local browser UI** with authenticated dashboard views
- **Ship a versioned runtime contract** in x.x.x format, with the UI popup and build metadata reading the same semver value for release transparency
- **Expose the core implementation as a shared library** so the CLI executable stays lightweight without duplicating source objects

Works with:
- **Portfolio files** (CSV/JSON) — no broker account needed
- **Live Upstox accounts** — supply a valid access token obtained via OAuth
- **Offline broker payloads** — analyze saved data

---

## Quick Start

Build and start the local web UI:

```bash
./run.sh --web
```

Set `UPSTOX_API_KEY`, `UPSTOX_API_SECRET`, and `UPSTOX_ACCESS_TOKEN` in the
shell or a `chmod 600` `~/.upstox.env` file before starting live mode. On
Linux/macOS, updating the token in this protected file while the dashboard is
running takes effect on the next server-side API request; click **Refresh**.
Windows users must restart the dashboard after rotating the token. Never
put credentials in `run.sh`, JSON config, source control, or command arguments.
Open [http://127.0.0.1:8080](http://127.0.0.1:8080).
Use `./build/portfolio_health --version` to print the running build version.
The browser never receives broker credentials.

The web UI requires a secret code configured outside the repository. The recommended local setup is a protected environment file with the same value the server reads:

```bash
printf '%s\n' "export FOLIO_LOGIN_CODE='070923'" >> ~/.upstox.env
chmod 600 ~/.upstox.env
source ~/.upstox.env
./run.sh --web
```

You can also keep a local fallback file for the browser login only if you prefer a file-based secret:

```bash
printf '%s\n' '070923' > .folio_login_code
chmod 600 .folio_login_code
./run.sh --web
```

The login page has only a secret-code field: there is no phone-number or
sign-up flow. Successful login creates an HttpOnly session cookie with a
one-hour lifetime. Logout
invalidates that session and redirects to `/login`. Do not commit the code or
put it in browser JavaScript.

---

## Documentation Index
### Current release
- **[Release Notes v2.5.2](RELEASE_NOTES_V2.5.2.md)** — isolate Windows build output and running dashboard sessions
- **[Implementation Summary v2.5.2](IMPLEMENTATION_SUMMARY_V2.5.2.md)** — private CMake/Bazel runtime copies and regression coverage
- **[Release Notes v2.5.1](RELEASE_NOTES_V2.5.1.md)** — labeled visual badges for RSI/MACD states and clearer result cards
- **[Implementation Summary v2.5.1](IMPLEMENTATION_SUMMARY_V2.5.1.md)** — result hierarchy, explicit WAIT, and accessibility
- **[Release Notes v2.5.0](RELEASE_NOTES_V2.5.0.md)** — calculate RSI and MACD from daily candles for selected holdings
- **[Implementation Summary v2.5.0](IMPLEMENTATION_SUMMARY_V2.5.0.md)** — correct MACD signal/histogram and return WAIT for short history
- **[Release Notes v2.4.7](RELEASE_NOTES_V2.4.7.md)** — align attention totals with the visible signal labels
- **[Implementation Summary v2.4.7](IMPLEMENTATION_SUMMARY_V2.4.7.md)** — signal counts, unchanged row actions, and post-login popup
- **[Release Notes v2.4.6](RELEASE_NOTES_V2.4.6.md)** — pass live company identity to single-stock news analysis
- **[Implementation Summary v2.4.6](IMPLEMENTATION_SUMMARY_V2.4.6.md)** — popup CSV fix, compatibility, security, and login-popup note
- **[Release Notes v2.4.5](RELEASE_NOTES_V2.4.5.md)** — align Deeper Analysis evidence categories with Python `display_label`
- **[Implementation Summary v2.4.5](IMPLEMENTATION_SUMMARY_V2.4.5.md)** — category root cause, safe legacy rendering, and post-login popup
- **[Release Notes v2.4.4](RELEASE_NOTES_V2.4.4.md)** — isolate Bazel output when a legacy running app locks its executable
- **[Implementation Summary v2.4.4](IMPLEMENTATION_SUMMARY_V2.4.4.md)** — safe build fallback without stopping the app or tracking patches
- **[Release Notes v2.4.3](RELEASE_NOTES_V2.4.3.md)** — stage Windows Bazel executables to keep build outputs replaceable
- **[Implementation Summary v2.4.3](IMPLEMENTATION_SUMMARY_V2.4.3.md)** — unique runtime copies preserve existing app sessions during builds
- **[Release Notes v2.4.2](RELEASE_NOTES_V2.4.2.md)** — generate ignored Bazel patches locally and unblock safe incremental builds
- **[Implementation Summary v2.4.2](IMPLEMENTATION_SUMMARY_V2.4.2.md)** — patch-free Git workflow, rebuild safety, and login-popup note
- **[Release Notes v2.4.1](RELEASE_NOTES_V2.4.1.md)** — initial Windows Bazel 9 compatibility patch restoration
- **[Implementation Summary v2.4.1](IMPLEMENTATION_SUMMARY_V2.4.1.md)** — root cause, regression test, and login-popup note
- **[Release Notes v2.4.0](RELEASE_NOTES_V2.4.0.md)** — improve Deeper Analysis identity and news-fetch throughput with per-symbol caching
- **[Implementation Summary v2.4.0](IMPLEMENTATION_SUMMARY_V2.4.0.md)** — company-name queries, bounded concurrency, publication-time cache, and login-popup note
- **[Release Notes v2.3.0](RELEASE_NOTES_V2.3.0.md)** — group Deeper Analysis category chips by Python display labels
- **[Implementation Summary v2.3.0](IMPLEMENTATION_SUMMARY_V2.3.0.md)** — preserve both scorers, display-label grouping, tests, and login-popup note
- **[Release Notes v2.2.0](RELEASE_NOTES_V2.2.0.md)** — use holdings data for Day P&L when short-term positions are empty
- **[Implementation Summary v2.2.0](IMPLEMENTATION_SUMMARY_V2.2.0.md)** — root cause, broker day-change parsing, unavailable-data handling, and login-popup note
- **[Release Notes v2.1.0](RELEASE_NOTES_V2.1.0.md)** — prevent incomplete live quotes from resetting Overview Day P&L
- **[Implementation Summary v2.1.0](IMPLEMENTATION_SUMMARY_V2.1.0.md)** — root cause, stable snapshot display, cross-platform behavior, and login-popup note
- **[Release Notes v2.0.84](RELEASE_NOTES_V2.0.84.md)** — show the canonical health-score breakdown and separate Day P&L in Overview
- **[Implementation Summary v2.0.84](IMPLEMENTATION_SUMMARY_V2.0.84.md)** — root cause, authenticated snapshot endpoint, regression coverage, and login-popup note
- **[Release Notes v2.0.83](RELEASE_NOTES_V2.0.83.md)** — evidence-based advisory labels, signal input handling, and local paper-signal metadata
- **[Implementation Summary v2.0.83](IMPLEMENTATION_SUMMARY_V2.0.83.md)** — implementation details, compatibility, security boundaries, and login-popup note
- **[Release Notes v2.0.82](RELEASE_NOTES_V2.0.82.md)** — display Day P&L to two decimal places
- **[Implementation Summary v2.0.82](IMPLEMENTATION_SUMMARY_V2.0.82.md)** — consistent precision for initial and live dashboard values
- **[Release Notes v2.0.81](RELEASE_NOTES_V2.0.81.md)** — fix Bazel package loading when Windows-only curl files are absent
- **[Implementation Summary v2.0.81](IMPLEMENTATION_SUMMARY_V2.0.81.md)** — preserve Windows curl linking while allowing Linux/macOS Bazel builds
- **[Release Notes v2.0.80](RELEASE_NOTES_V2.0.80.md)** — safely reload a rotated token from a private file and improve stale-token recovery
- **[Implementation Summary v2.0.80](IMPLEMENTATION_SUMMARY_V2.0.80.md)** — root cause, secure file handling, and post-login popup note
- **[Release Notes v2.0.79](RELEASE_NOTES_V2.0.79.md)** — add cross-platform C++ log levels and credential-safe diagnostics
- **[Implementation Summary v2.0.79](IMPLEMENTATION_SUMMARY_V2.0.79.md)** — shared logger, runtime diagnostics, and post-login popup note
- **[Release Notes v2.0.78](RELEASE_NOTES_V2.0.78.md)** — update PortfolioSense naming, align patch version, and streamline the Windows launcher
- **[Implementation Summary v2.0.78](IMPLEMENTATION_SUMMARY_V2.0.78.md)** — preserve Stock API boundaries and summarize the post-login popup change
- **[Release Notes v2.0.77](RELEASE_NOTES_V2.0.77.md)** — fix Bazel version display and keep market-holiday tooltip text readable
- **[Implementation Summary v2.0.77](IMPLEMENTATION_SUMMARY_V2.0.77.md)** — define Bazel version metadata and contain wrapped tooltip text
- **[Release Notes v2.0.76](RELEASE_NOTES_V2.0.76.md)** — ignore local credential variants and Windows IDE/build state
- **[Implementation Summary v2.0.76](IMPLEMENTATION_SUMMARY_V2.0.76.md)** — reduce accidental secret and generated-file staging risk
- **[Release Notes v2.0.75](RELEASE_NOTES_V2.0.75.md)** — fix Windows Bazel output locking and C++ warnings
- **[Implementation Summary v2.0.75](IMPLEMENTATION_SUMMARY_V2.0.75.md)** — identify a running Bazel output and remove unreachable code
- **[Release Notes v2.0.74](RELEASE_NOTES_V2.0.74.md)** — enable WSS for Windows Bazel live-market feeds
- **[Implementation Summary v2.0.74](IMPLEMENTATION_SUMMARY_V2.0.74.md)** — configure vcpkg libcurl WebSocket support for Windows
- **[Release Notes v2.0.73](RELEASE_NOTES_V2.0.73.md)** — load approved Windows web credentials before starting the server
- **[Implementation Summary v2.0.73](IMPLEMENTATION_SUMMARY_V2.0.73.md)** — diagnose and fix localhost connection refusal
- **[Release Notes v2.0.72](RELEASE_NOTES_V2.0.72.md)** — open the Windows web UI only after the local server is ready
- **[Implementation Summary v2.0.72](IMPLEMENTATION_SUMMARY_V2.0.72.md)** — root cause, readiness checking, and preserved credential handling
- **[Release Notes v2.0.71](RELEASE_NOTES_V2.0.71.md)** — harden Windows build/launcher behavior and scope project Python tests
- **[Implementation Summary v2.0.71](IMPLEMENTATION_SUMMARY_V2.0.71.md)** — root cause, safe rebuild boundaries, and preserved Stock API security
- **[Release Notes v2.0.70](RELEASE_NOTES_V2.0.70.md)** — Windows, Linux, and macOS runtime adapters; shell-free Python analysis invocation
- **[Implementation Summary v2.0.70](IMPLEMENTATION_SUMMARY_V2.0.70.md)** — platform operation boundaries, security hardening, and preserved Stock API behavior
- **[Release Notes v2.0.69](RELEASE_NOTES_V2.0.69.md)** — explicit holiday API failure statuses, stale-calendar visibility, and accessible dashboard loading state
- **[Implementation Summary v2.0.69](IMPLEMENTATION_SUMMARY_V2.0.69.md)** — remaining partial review findings completed
- **[Release Notes v2.0.68](RELEASE_NOTES_V2.0.68.md)** — fix scheduler, HTTP, session, and fail-closed integration behavior
- **[Implementation Summary v2.0.68](IMPLEMENTATION_SUMMARY_V2.0.68.md)** — root causes, tests, and deliberately unavailable integrations
- **[Release Notes v2.0.67](RELEASE_NOTES_V2.0.67.md)** — remove duplicate Overview Refresh card and stabilize eye controls
- **[Implementation Summary v2.0.67](IMPLEMENTATION_SUMMARY_V2.0.67.md)** — delegated metric visibility events and retained preference
- **[Release Notes v2.0.66](RELEASE_NOTES_V2.0.66.md)** — show actionable causes for Upstox auth and network refresh failures
- **[Implementation Summary v2.0.66](IMPLEMENTATION_SUMMARY_V2.0.66.md)** — safe refresh diagnostics and retained view behavior
- **[Release Notes v2.0.65](RELEASE_NOTES_V2.0.65.md)** — prevent manual Refresh failure when it overlaps an initial portfolio snapshot
- **[Implementation Summary v2.0.65](IMPLEMENTATION_SUMMARY_V2.0.65.md)** — coalesce forced refreshes with an in-flight snapshot
- **[Release Notes v2.0.64](RELEASE_NOTES_V2.0.64.md)** — recover transient holdings transport failures during manual refresh
- **[Implementation Summary v2.0.64](IMPLEMENTATION_SUMMARY_V2.0.64.md)** — bounded retry and dashboard timeout budgeting
- **[Release Notes v2.0.63](RELEASE_NOTES_V2.0.63.md)** — Day P&L visibility and refresh-card layout fix
- **[Implementation Summary v2.0.63](IMPLEMENTATION_SUMMARY_V2.0.63.md)** — live-update-safe masking and regression coverage
- **[Release Notes v2.0.62](RELEASE_NOTES_V2.0.62.md)** — one Refresh label and Market value visibility control
- **[Implementation Summary v2.0.62](IMPLEMENTATION_SUMMARY_V2.0.62.md)** — accessible value masking and regression coverage
- **[Release Notes v2.0.61](RELEASE_NOTES_V2.0.61.md)** — bound backend snapshot requests for reliable manual refresh
- **[Implementation Summary v2.0.61](IMPLEMENTATION_SUMMARY_V2.0.61.md)** — bounded upstream calls and browser deadline alignment
- **[Release Notes v2.0.60](RELEASE_NOTES_V2.0.60.md)** — make manual retry reliable during automatic polling
- **[Implementation Summary v2.0.60](IMPLEMENTATION_SUMMARY_V2.0.60.md)** — direct button listeners and queued refresh
- **[Release Notes v2.0.59](RELEASE_NOTES_V2.0.59.md)** — stalled requests no longer block manual refresh
- **[Implementation Summary v2.0.59](IMPLEMENTATION_SUMMARY_V2.0.59.md)** — request timeout and reliable refresh actions
- **[Release Notes v2.0.58](RELEASE_NOTES_V2.0.58.md)** — Alerts observer loop root cause and dashboard stability
- **[Implementation Summary v2.0.58](IMPLEMENTATION_SUMMARY_V2.0.58.md)** — idempotent normalization and reduced observer workload
- **[Release Notes v2.0.57](RELEASE_NOTES_V2.0.57.md)** — live refresh crash prevention and dashboard performance
- **[Implementation Summary v2.0.57](IMPLEMENTATION_SUMMARY_V2.0.57.md)** — bounded polling, authenticated data handling, and tests
- **[Release Notes v2.0.56](RELEASE_NOTES_V2.0.56.md)** — root cause and fix for builds using libcurl without WSS
- **[Implementation Summary v2.0.56](IMPLEMENTATION_SUMMARY_V2.0.56.md)** — WebSocket-enabled dependency and capability guard
- **[Release Notes v2.0.55](RELEASE_NOTES_V2.0.55.md)** — reliable WebSocket sends, live quote matching, and reconnect diagnostics
- **[Implementation Summary v2.0.55](IMPLEMENTATION_SUMMARY_V2.0.55.md)** — streaming reliability, dashboard updates, and validation
- **[Release Notes v2.0.54](RELEASE_NOTES_V2.0.54.md)** — server-side Upstox V3 WebSocket and live Overview quotes
- **[Implementation Summary v2.0.54](IMPLEMENTATION_SUMMARY_V2.0.54.md)** — architecture, security boundary, and validation summary
- **[Release Notes v2.0.53](RELEASE_NOTES_V2.0.53.md)** — JSON view grouped under Operations and responsive dashboard optimization
- **[Release Notes v2.0.52](RELEASE_NOTES_V2.0.52.md)** — sliding session renewal for long-running dashboard tabs
- **[Release Notes v2.0.51](RELEASE_NOTES_V2.0.51.md)** — token-aware refresh status and dashboard stability
- **[Release Notes v2.0.50](RELEASE_NOTES_V2.0.50.md)** — launcher rebuilds stale application binaries
- **[Release Notes v2.0.49](RELEASE_NOTES_V2.0.49.md)** — concurrent request handling for long-running dashboard stability
- **[Release Notes v2.0.48](RELEASE_NOTES_V2.0.48.md)** — resilient long-running data availability
- **[Release Notes v2.0.47](RELEASE_NOTES_V2.0.47.md)** — query-based API routing and responsive Fundamentals popup
- **[Release Notes v2.0.46](RELEASE_NOTES_V2.0.46.md)** — working manual refresh during upstream backoff
- **[Release Notes v2.0.45](RELEASE_NOTES_V2.0.45.md)** — Deeper analysis symbol deduplication and category consistency
- **[Release Notes v2.0.44](RELEASE_NOTES_V2.0.44.md)** — long-running dashboard reliability and upstream retry backoff
- **[Release Notes v2.0.43](RELEASE_NOTES_V2.0.43.md)** — unified Market news tab and dashboard optimization
- **[Release Notes v2.0.42](RELEASE_NOTES_V2.0.42.md)** — shell token precedence and 401 recovery
- **[Release Notes v2.0.41](RELEASE_NOTES_V2.0.41.md)** — Som Baran Portfolio CSV download
- **[Release Notes v2.0.40](RELEASE_NOTES_V2.0.40.md)** — Operations workspace consolidation
- **[Release Notes v2.0.39](RELEASE_NOTES_V2.0.39.md)** — web log capture and background refresh optimization
- **[Release Notes v2.0.38](RELEASE_NOTES_V2.0.38.md)** — live API error handling and retry stability
- **[Release Notes v2.0.37](RELEASE_NOTES_V2.0.37.md)** — Upstox market holidays and special sessions
- **[Release Notes v2.0.36](RELEASE_NOTES_V2.0.36.md)** — consistent S.No table headers
- **[Release Notes v2.0.35](RELEASE_NOTES_V2.0.35.md)** — live Day P&L correction and responsive dashboard optimization
- **[High Level Design](HighLevelDesign.md)** — overall architecture, data flow, and component interaction
- **[Low Level Design](LowLevelDesign.md)** — API specifications, data structures, and implementation details  
- **[Release Notes v2.0.34](RELEASE_NOTES_V2.0.34.md)** — Deeper analysis category consistency and dashboard data clarity
- **[Release Notes v2.0.33](RELEASE_NOTES_V2.0.33.md)** — Dashboard navigation freeze fix and observer stability
- **[Release Notes v2.0.32](RELEASE_NOTES_V2.0.32.md)** — Stock API input hardening and browser output safety
- **[Release Notes v2.0.31](RELEASE_NOTES_V2.0.31.md)** — Deeper analysis visual correction and responsive dashboard polish
- **[Release Notes v2.0.30](RELEASE_NOTES_V2.0.30.md)** — Deeper analysis redesign and dashboard usability improvements
- **[Release Notes v2.0.29](RELEASE_NOTES_V2.0.29.md)** — Coverage reports, dashboard optimization, and release summary updates
- **[Release Notes v2.0.28](RELEASE_NOTES_V2.0.28.md)** — Global market news reliability and error handling
- **[Release Notes v2.0.26](RELEASE_NOTES_V2.0.26.md)** — Responsive navigation optimization
- **[Release Notes v2.0.25](RELEASE_NOTES_V2.0.25.md)** — Global news error handling and release summary
- **[Release Notes v2.0.24](RELEASE_NOTES_V2.0.24.md)** — Global market news and Summary Dashboard tabs
- **[Release Notes v2.0.23](RELEASE_NOTES_V2.0.23.md)** — Retry Deeper analysis after wake/network interruption
- **[Release Notes v2.0.22](RELEASE_NOTES_V2.0.22.md)** — Recover dashboard views after system sleep
- **[Release Notes v2.0.21](RELEASE_NOTES_V2.0.21.md)** — Recover from transient DNS failures during long runs
- **[Release Notes v2.0.20](RELEASE_NOTES_V2.0.20.md)** — Prevent stale fallback values being shown as live
- **[Release Notes v2.0.19](RELEASE_NOTES_V2.0.19.md)** — Live holdings valuation and fallback diagnostics
- **[Release Notes v2.0.18](RELEASE_NOTES_V2.0.18.md)** — Accuracy-first Deeper analysis and dashboard reliability
- **[Release Notes v2.0.17](RELEASE_NOTES_V2.0.17.md)** — News fallback and Overview market-value reliability
- **[Release Notes v2.0.16](RELEASE_NOTES_V2.0.16.md)** — Deeper analysis category stock visibility
- **[Release Notes v2.0.15](RELEASE_NOTES_V2.0.15.md)** — Alerts usability and decision-group stock visibility
- **[Release Notes v2.0.14](RELEASE_NOTES_V2.0.14.md)** — automated CMake and Bazel regression testing
- **[Release Notes v2.0.13](RELEASE_NOTES_V2.0.13.md)** — resilient dashboard JSON handling
- **[Release Notes v2.0.12](RELEASE_NOTES_V2.0.12.md)** — filter cleanup and dashboard UI optimization
- **[Release Notes v2.0.11](RELEASE_NOTES_V2.0.11.md)** — optimized table sorting and UI improvements
- **[Release Notes v2.0.10](RELEASE_NOTES_V2.0.10.md)** — JSON resilience, API error handling, dependency management
- **[Release Notes v2.0.0](RELEASE_NOTES_V2.0.0.md)** — v2.0 baseline with shared library and Bazel support
- **[Security Audit](SECURITY_OPTIMIZATION_AUDIT.md)** — attack surface analysis and hardening recommendations
- **[Security Summary](SECURITY_SUMMARY.md)** — HTTPS boundaries, token handling, validation rules
- **[Portfolio Health Model](PortfolioHealthModel.md)** — scoring algorithm and health metric calculations
- **[Build Fixes v2.0.0](BUILD_FIXES_V2.0.0.md)** — initial 2.0 build system and dependency resolution

The browser UI provides Overview, Market news, Alerts, Deeper analysis, Fundamentals, Operations, and Summary Dashboard tabs. Operations contains Positions, Data health, Configuration, JSON, and Download subviews. JSON is a read-only view of the authenticated holdings payload. Holdings and news refresh while live-data views are active; Configuration and Download do not trigger polling. Market news is filtered to normalized symbols in `config/holding.csv`; Alerts lists every holding, adds a serial number, links available `Why` explanations to Market news, and provides advisory sentiment without placing orders.

### Architecture guidance

The recommended production pattern for PortfolioSense is a local monolith with an internal task scheduler and async worker queue. This approach keeps the stock API, the browser UI, and the analysis jobs tightly controlled in one trusted process, instead of expanding the system into a distributed workflow mesh too early.

The local-first design provides:
- a single entry point for credential handling
- safe background refresh jobs that do not block the UI
- a clear upgrade path to a distributed worker model only when scaling and isolation become real requirements

### Release notes

- `2.0.81` — Allow Bazel package loading when the Windows-only staged vcpkg curl files are absent on Linux/macOS; keep the Windows libcurl import and WSS-enabled linking path intact; preserve authenticated, server-side, read-only Stock API behavior; and summarize the fix in the post-login popup.
- `2.0.80` — Reload a rotated Upstox token from the private environment file on Linux/macOS without restarting the dashboard. Read the file as data (never execute it), require a user-owned regular file with mode `0600`, accept only a validated token assignment, and preserve fresh inherited-token precedence. Keep credentials server-side, explain that the UI login is separate from broker OAuth, require restart on Windows, and summarize the change in the post-login popup.
- `2.0.79` — Add a dependency-free C++17 logger shared by Windows and Linux builds, with timestamped debug/info/warning/error messages and `FOLIO_LOG_LEVEL` filtering; route diagnostics through stderr without altering stdout JSON, avoid logging credentials or raw authenticated responses, and summarize the update in the post-login popup.
- `2.0.78` — Rename the GitHub project references to PortfolioSense, align the patch version across build metadata and documentation, and avoid adding the libcurl DLL directory to PATH twice in the Windows launcher; retain legacy cache/log locations, preserve the authenticated read-only Stock API boundary, and summarize the update in the post-login popup.
- `2.0.77` — Define `PORTFOLIO_HEALTH_VERSION` for Bazel core and executable targets so Bazel builds report the actual semver instead of `unknown`; wrap long market-holiday tooltip text within a responsive dark tooltip with readable contrast; update the post-login popup and preserve authenticated, read-only Stock API access and Linux runtime behavior.
- `2.0.76` — Ignore common local `.env.*` files and login-file backups while allowing safe `.env.example` and `.env.template` files; exclude Windows Visual Studio user state, CMake user presets, and generated CMake metadata; document that ignore rules prevent accidental staging but do not untrack existing secrets; preserve Linux build/runtime behavior and summarize the change in the post-login popup.
- `2.0.75` — Remove a duplicate unreachable dashboard-script return and explicitly discard the result of JSON syntax validation; before Bazel build/clean, detect whether the exact output executable is still running and report its PID without terminating it; keep other web behavior, Windows WSS setup, Linux behavior, and server-side Stock API boundaries unchanged; summarize in the post-login popup.
- `2.0.74` — Fix Windows Bazel live-feed reconnects caused by vcpkg's default curl package omitting WSS; install `curl[websockets]` into the project-local vcpkg root instead of reusing a plain-curl package; require explicit `CURL_ROOT` overrides to provide WSS-enabled libcurl; keep TLS verification, trusted Upstox endpoints, server-side credentials, Linux behavior, and post-login popup summary.
- `2.0.73` — Fix `run.bat --web` exiting before the server started when credentials existed only in the user's `.upstox.env`; parse only approved API/login assignments without executing shell code; keep inherited values authoritative, reject reparse-point env files, and do not log credentials; open the browser only after the launched server is listening; retain authenticated, read-only Stock API behavior and summarize in the post-login popup.
- `2.0.72` — Fix `run.bat --web` not opening the browser: wait for the local server socket to accept connections before opening `http://localhost:8080/`; surface startup/browser errors; keep server output in the private web log, forward all application arguments, preserve Linux behavior, and summarize the fix in the post-login popup.
- `2.0.71` — Fix Windows launcher stale-build detection by tracking platform adapters and the core DLL; reject rebuild paths outside the project or containing reparse points; scope Python regression tests to `tests/python` to avoid Bazel external-workspace collection; preserve Linux behavior and authenticated read-only Stock API access; summarize the fix in the post-login popup.
- `2.0.70` — Add platform-specific adapters for Windows, Linux, and macOS socket, temp-file, executable path, process, environment, and secure-random operations; invoke Python with argument arrays rather than shell command strings; clean up temporary analysis files on exceptions; retain portfolio logic and authenticated, read-only Upstox behavior; summarize changes in the post-login popup.
- `2.0.69` — Return HTTP 502 with an explicit error payload when Upstox holiday data is unavailable and there is no valid cached calendar; mark retained calendars stale and identify estimated regular hours in the market-status tooltip; expose loading state and discard stale responses/cache updates across dashboard views; preserve read-only broker access and server-side credentials; summarize the changes in the post-login popup.

- `2.0.68` — Synchronize scheduler lifecycle and honor task priority; return correct 404/405/502 responses; generate session IDs from OS randomness and rate-limit invalid logins; prevent placeholder orders, 2FA, notification channels, and ML models from reporting success; fail risk simulation closed when sector exposure is unavailable; keep credentials server-side and summarize the release in the login popup.

- `2.0.67` — Remove the duplicate Overview Update/Refresh metric card while retaining the main Refresh control; route Market Value and Day P&L eye clicks through event delegation on the stable view container and preserve mask state on rerender; retain existing UI performance work, session-protected Stock API routes, and server-side credentials, and summarize the changes in the post-login popup.
- `2.0.66` — Show safe, actionable Refresh failure messages for rejected Upstox access tokens (HTTP 401/403), DNS/network failures, and other snapshot errors instead of suppressing the cause when the dashboard has rendered data; preserve the existing view, avoid returning raw backend exception details, and explain token renewal/network recovery in the login popup.
- `2.0.65` — Fix manual Refresh failing when it collides with the first in-flight server snapshot and no cached or local data exists: wait for the snapshot lock, reuse a snapshot created while waiting, and preserve the non-forced stale/local fallback path; retain authenticated Stock API access and server-side credentials and summarize the fix in the post-login popup.
- `2.0.64` — Retry the required Upstox holdings request once for retryable transport errors and set a shared 50-second browser deadline to cover the bounded server-side snapshot request budget; keep optional positions/news failures isolated, preserve auth and server-side credentials, and summarize the fix in the post-login popup.
- `2.0.63` — Fix the Overview refresh button overlapping its label by removing the `Manual` wording and placing the action beneath `Update`; add an accessible Day P&L eye control, store only each metric's visibility preference, preserve masking across live updates and rerenders, and summarize the fix in the post-login popup without changing authenticated Stock API access.
- `2.0.62` — Remove duplicate Refresh wording from the Overview metric by labeling it Manual update, add an accessible eye button to hide/show Market value, retain only the visibility preference locally, and keep live quote updates synchronized with hidden state; preserve existing refresh behavior and authenticated server-side Stock API access and document the change in the post-login popup.
- `2.0.61` — Fix the root cause of repeated Refresh failures: browser calls timed out while the server still held the snapshot lock during up to three sequential Upstox requests, each with 30-second timeouts and retries. Bound holdings, positions, and news calls made by snapshot generation to one 10-second attempt each and align browser request deadlines to 35 seconds; keep existing manual refresh queuing, authentication, and rate limiting and document the fix in the post-login popup.
- `2.0.60` — Fix the visible retry control not triggering a new authenticated snapshot request: bind directly to retry and metric refresh buttons when created, queue manual refresh clicks that occur during a single-flight automatic request, and use a common refresh finalizer across polling/wake/manual paths; retain v2.0.59 request timeouts and server-side API credentials and summarize this in the post-login popup.
- `2.0.59` — Fix manual refresh getting stuck behind dashboard API requests that never complete: apply a 15-second abort timeout through response-body consumption, restore refresh controls reliably, and route Overview and retry buttons through delegated click handling; preserve authenticated server-side Stock API access and summarize the fix in the post-login popup.
- `2.0.58` — Fix an Alerts MutationObserver feedback loop caused by assigning the same heading text on every observed descendant mutation; make normalization idempotent and scope page-level observers to top-level rendered-view changes to avoid repeated full-page scans during live updates.
- `2.0.57` — Prevent stalled live-quote responses from accumulating overlapping browser requests with a single-flight guard, bounded timeout, and hidden-tab cancellation; use constant-time quote-to-holding lookup and preserve the authenticated server-side Stock API boundary; document the fix in the post-login popup.
- `2.0.56` — Fix the root cause of `Unsupported protocol`: the distro libcurl did not advertise WSS support. Pin a Conan libcurl release with `with_websockets=True`, make that dependency the standard build, and fail clearly at startup if a direct/non-Conan build lacks WSS; retain the existing trusted-host and TLS checks and document the correction in the login popup.
- `2.0.55` — Resume partial/non-blocking WebSocket writes and ping responses until complete with a bounded timeout; return a short authenticated feed diagnostic to the Overview; correlate each quote by instrument key and refresh row-level live Last/P&L values; retain TLS and URL validation and document the post-login fix popup.
- `2.0.54` — Implement Upstox Market Data Feed V3 over a verified server-side WebSocket, constrain subscriptions to 100 validated instrument keys, decode bounded Protobuf frames, expose only cached quotes through an authenticated same-origin endpoint, update the visible Overview without disclosing the authorized URL or token, and document the release in the post-login popup.
- `2.0.53` — Move the escaped, read-only holdings JSON view into the existing Operations workspace, keeping its authenticated endpoint and Stock API security boundary; preserve responsive layout and rendering optimizations across dashboard pages; add a post-login release popup summary and regression coverage.
- `2.0.52` — Fix the one-hour dashboard interruption by sliding the existing one-hour idle expiry, renewing the HttpOnly cookie on authenticated traffic, and refreshing visible low-traffic tabs through a local endpoint with no Stock API calls; expire inactive sessions and clean them up on login.
- `2.0.51` — Redirect expired browser sessions to login instead of leaving the dashboard stuck on a parsed login response; distinguish expired Upstox tokens from ordinary offline fallback, reuse the retained snapshot's token warning after refresh failures, improve refresh-control styling, and document token restart requirements.
- `2.0.50` — Make `run.sh` rebuild incrementally when sources or build metadata postdate the executable, fixing an old binary being launched after source changes; preserve explicit clean rebuild behavior and add launcher regression tests.
- `2.0.49` — Process browser connections concurrently with a fixed maximum of eight workers; return cached/stale or local bootstrap data when another request already owns the snapshot refresh lock; keep the last rendered page visible with a warning after transient refresh failures; retain existing authentication and upstream retry controls.
- `2.0.48` — Preserved the last successful live snapshot ahead of the static CSV fallback during Upstox failures; resolved holdings and saved-news paths from the project root so fallback works independently of launch directory; added explicit expired-token guidance and regression coverage.
- `2.0.47` — Preserved query strings for query-routed APIs while stripping the explicit allowlisted manual-refresh query only; fixed Fundamentals popup summary table overflow; added routing/layout regression checks and a post-login release summary.
- `2.0.46` — Made toolbar Refresh and error-state Retry now bypass the server's automatic snapshot cooldown for one authenticated refresh attempt; rate-limited manual refreshes to once per 10 seconds; added progress/disabled state and regression checks.
- `2.0.45` — Deduplicated Deeper analysis by normalized live symbol; switched Python results to structured JSON parsing; aggregated values for repeated instrument positions; aligned category counts and symbol lists with the unique rows rendered by the UI; removed the redundant category fetch observer; added regression tests and a post-login fix summary.
- `2.0.44` — Extended the shared server snapshot cache to reduce Upstox request volume; added bounded retry backoff and explicitly labeled last-known-good snapshots during outages; kept holdings available when news alone is unavailable; refreshed the post-login fix summary and added regression coverage.
- `2.0.43` — Merged the duplicate News and Global market news tabs into a single Market news view backed by the existing authenticated holdings news snapshot; removed the redundant browser request while retaining the legacy backend route; optimized shared responsive rendering and reduced-motion behavior across dashboard pages; documented the post-login release popup.
- `2.0.42` — Changed `run.sh` to use `~/.upstox.env` only for missing credentials while preserving shell-provided API values; added a regression test for a fresh shell access token overriding a stale file value.
- `2.0.41` — Added an Operations > Download subview that exports holdings from the existing authenticated payload; CSV quoting and spreadsheet-formula neutralization are applied client-side with no new API route or credentials exposed.
- `2.0.40` — Grouped Positions, Data health, and Configuration under an Operations tab with keyboard-accessible in-page views; preserved their current renderers and APIs and suppressed automatic live-data refresh while Configuration is selected.
- `2.0.39` — Capture C++ stdout/stderr for web launches to a private per-user log with a configurable path; leave non-web commands unchanged; pause active-page API polling while hidden and recover on visibility; add launcher tests for both behaviors.
- `2.0.38` — Standardized snapshot failures as error payloads, prevented failed requests from rendering as zero holdings, added explicit token-renewal and retry states, and throttled automatic retries for auth/transient failures. Error details remain server-side; manual refresh clears retry backoff.
- `2.0.37` — Added a session-protected Upstox market-holidays route with strict payload validation and a 12-hour cache. The IST market badge now reports NSE holidays, special sessions, and the next NSE trading holiday; existing weekday and normal-hours behavior remains the fallback. Added payload regression coverage and a post-login popup summary.
- `2.0.36` — Replaced hash serial headers with `S.No` across dashboard tables, kept serial columns non-sortable, and made serial insertion idempotent after refresh or sorting.
* `2.0.35` — Fixed the Overview Day P&L for live holdings without an explicit day change, normalized local CSV totals to avoid quantity being applied twice, improved shared responsive sizing across dashboard pages, added a focused day-P&L regression assertion, and refreshed the right-side post-login popup.

* `2.0.8` — Added Bazel build compatibility alongside the existing CMake path, tightened repository hygiene by ignoring generated Python and secret files, refreshed the right-side fix summary to cover the build and repo-cleanup patch, and updated the build helper to select the appropriate backend without changing the live stock API security or the browser contract.
* `2.0.7` — Fixed the broken Alerts tab and duplicate browser-rendering logic, corrected the Deeper analysis category labels and action normalization so the counts and buttons match the same canonical values, refreshed the right-side fix summary to document the shipped patch, preserved the stock API hardening and local-first design, and kept the build metadata aligned with the x.x.x semver format.
* `2.0.17` — Fixed the empty News fallback and stale Overview market-value rendering by retaining recent saved articles when the broker token is stale or the holdings key set is empty, preferring broker-reported `current_value`/`market_value` before any derived fallback, logging a stale access-token warning in the browser and backend, and refreshing the right-side release summary to document the actual production fix shipped in this patch.

* `2.0.6` — Fixed the live Market Value mismatch by preferring the broker-reported `current_value`/`market_value` before falling back to price × quantity, refreshed the right-side release summary so it describes the actual fix shipped in this patch, preserved the upstream stock API hardening and local-first design, and kept the build metadata aligned with the x.x.x semver format.
* `2.0.5` — Fixed the login secret validation so `.folio_login_code` and `FOLIO_LOGIN_CODE` values are trimmed, URL-decoded, and compared safely before a session is created; refreshed the right-side release popup to summarize the fix; preserved the stock API hardening and local-first architecture; and kept the build metadata aligned with the x.x.x semver format.
* `2.0.4` — Tightened the stock API boundary by validating Upstox hosts, disabling unsafe redirects, and blocking non-HTTPS or untrusted broker routes; refreshed the versioned right-side fix summary popup to reflect the current patch; preserved the local-first task scheduler and saved-news fallbacks; added gtest and pytest regression coverage for security and Python analysis flows; and kept the web and CLI release notes consistent with the x.x.x semver format.
* `2.0.3` — Fixed the Deeper analysis backend CLI pathing issue so the Python runner works from any working directory, hardened the external API calls against missing/expired auth and invalid host patterns, improved the news page fallback behavior for empty or stale results, aligned the fundamentals popup layout for the browser UI, introduced a local-first internal task scheduler and async worker queue for background jobs, and refreshed the right-side summary popup to document the actual production fixes.
* `2.0.2` — Fixed the live TLS crash caused by mixing Conan OpenSSL headers with system libcurl's OpenSSL ABI. The default build now lets system libcurl own its verified HTTPS stack and uses OpenSSL-backed helpers only when matching development files are available; redirects to untrusted hosts are blocked.
* `2.0.1` — Hardened the live stock API path with HTTPS-only enforcement, trusted-Host allowlisting for Upstox endpoints, strict input validation for symbols/quantities/prices, secure memory-safe token handling, and a release-notes summary popup that explains the applied security fix in the right-side UI.
* `2.0.0` — Added real-time WebSocket streaming for holdings and market quotes, expanded technical indicators (RSI, MACD, Bollinger Bands, Stochastic), integrated ML models for predictive analysis, added signal generation engine with automated risk scoring, implemented Orders API integration for automated trade execution, added push notifications for mobile/desktop alerts, and created comprehensive WebSocket streaming infrastructure.
* `1.13.0` — Removed embedded broker and news-provider credentials, blocked bearer-token forwarding to untrusted API hosts, disabled credential-bearing HTTP traces, and stopped exposing upstream response bodies in errors.
* `1.12.0` — Moved the Deeper analysis Python implementation and dependencies into PortfolioSense so it no longer runs code from the sibling market directory.
* `1.11.0` — Made Deeper analysis refresh its live snapshot every five minutes, added atomic end-of-day `holding.csv` updates, and made the PortfolioSense Python launcher independent of the current working directory.
* `1.10.0` — Fixed the Deeper analysis iterator error and added a Google News RSS fallback with configured India-market query context when API providers are rate-limited, rejected, or unavailable.
* `1.9.9` — Prevented raw saved news from bypassing Sombaran portfolio and 30-day filtering during fallback; Deeper Analysis categories now score only retained recent articles.
* `1.9.8` — Added Deeper Analysis news categorization counts with clickable stock lists and enforced a maximum 30-day article window for portfolio news.
* `1.9.7` — Disabled API/browser caching and labeled holdings as `upstox-live` or `local-fallback` so invalid-token data is never presented as a live API snapshot.
* `1.9.6` — Matched live Upstox holdings by instrument key, exposed the live portfolio market-value total, and normalized Deeper Analysis symbol matching.
* `1.9.5` — Normalized authenticated Upstox holdings with server-derived `current_value` fields so Web UI Market Value uses the live API holdings response.
* `1.9.4` — Updated Sombaran Portfolio Market Value to use reported holding values when available and display exact paise precision: `INR 490,597.61` for the current CSV snapshot.
* `1.9.3` — Fixed an infinite dashboard DOM-observer loop that caused Firefox to report the page as slow and left every tab stuck on Loading.
* `1.9.2` — Kept the Web UI usable when news or positions requests fail; holdings continue to render and the status line identifies partial data.
* `1.9.1` — Changed successful login from `204 No Content` to a browser-compatible `303 See Other` redirect so Firefox can follow the session login reliably.
* `1.9.0` — Corrected Overview stock and market-value calculations and restored the empty fourth metric slot as a manual Refresh button.
* `1.8.1` — Configured the three Upstox environment exports used by `run.sh --web`; replace them in the local script when rotating credentials.
* `1.8.0` — Added explicit environment exports and validation for the Upstox API key, API secret, and access token when starting the Web UI.
* `1.7.0` — Moved the Upstox access token to `UPSTOX_ACCESS_TOKEN` and added saved-news fallback when an overnight token expiry or transient Upstox news failure occurs. Browser responses now disable caching.
* `1.6.0` — Fixed Deeper analysis to render every live holding, including the full 51-stock portfolio, and to use an explicit saved-news fallback when fresh Python news is unavailable. News remains restricted to Sombaran Portfolio holdings.
* `1.5.1` — Removed the visible refresh-rate card from the Web UI. The dashboard continues using cached background synchronization to avoid unnecessary API traffic.
* `1.5.0` — Added a dismissible, version-aware What is new popup after login. It appears once per version and uses browser-local state so it does not add server requests.
* `1.4.2` — Hardened News filtering by normalizing portfolio symbols before matching, ensuring only Sombaran Portfolio holdings reach the News UI/API.
* `1.4.1` — Added the code-derived version label to the Web UI and sorted News articles newest first using their publication timestamps.
* `1.4.0` — Fixed Deeper analysis so missing news is reported as `No recent news` instead of incorrectly appearing as `Is ok to hold`; fast mode now retries a second symbol query and labels keyword-free articles as `Neutral news`.
* `1.3.1` — Improved the RSI momentum tool with input-order guidance, live price-count hints, sample data, accessible result status, and clearer interpretations.
* `1.3.0` — Added a Data health dashboard and browser-local Alerts acknowledgement controls. Health checks run holdings and news requests in parallel to keep the UI responsive.
* `1.2.1` — Clarified that Prometheus/Grafana monitoring is exposed by the web server through `/metrics`; alert notifications are triggered externally, not by a dashboard button.
* `1.2.0` — Added Prometheus review-action gauges and a ready-to-use rule file for notification triggers through Alertmanager or Grafana.
* `1.1.2` — Removed the raw instrument-key `Stock` column from the Alerts table; serial numbers and company names remain visible.
* `1.1.1` — Confirmed the Alerts page is text/table-only and does not render attached news images.
* `1.1.0` — Alert rows now cover the complete holdings list, include serial numbers, and link the `Why` explanation to matching News articles. Holdings without recent news remain visible with a neutral review state.

The authenticated web API also exposes Upstox market quotes:
`/api/market-quotes?instrument_key=...` returns the full v2 quote snapshot,
including OHLC, depth, volume, and circuit limits. `/api/market-quote/ohlc`
uses the v3 OHLC endpoint and requires `interval=1d`, `I1`, or `I30`. Both
routes accept comma-separated instrument keys and support up to 500 symbols.

### Real-Time Streaming (v2.0.54+)

For live Upstox holdings, the server obtains the Market Data Feed V3
authorization URL and connects to the trusted `wss://` host using TLS
verification. It subscribes to up to 100 validated instrument keys with binary
Protobuf frames, handles reconnects, and maintains a bounded-by-subscription
quote cache. The feed is decoded server-side; neither the access token nor the
authorized WebSocket URL is sent to the browser.

`GET /api/stream/quotes` is an authenticated, same-origin JSON snapshot of that
cache and connection state, not a WebSocket endpoint. The visible Overview
polls this local route every two seconds while updates are enabled and the tab
is active. `/api/market-feed/authorize` retains its authenticated route for
status-only authorization checks and does not return the authorized URL.

### Technical Indicators & Analysis (v2.0.0+)

`/api/technical-indicators/holdings?symbol=<current-holding>&period=14` maps a
selected symbol to the authenticated holdings snapshot, fetches its daily
history from the Upstox v3 historical-candle API, and calculates Wilder RSI
and MACD (EMA 12/26 with an EMA 9 signal line). The 90-calendar-day request is
bounded to one holding and occurs only when requested. A `wait` status is
returned until `max(34, period + 1)` valid candles are available; no missing
prices are invented. The UI displays the candle count and latest candle date.

`/api/rsi?closes=<oldest,...,latest>&period=14` remains a compatibility
endpoint for Wilder RSI calculations from supplied chronological closes.
Indicator output is advisory and not a trade guarantee.

### Signal Generation & Insights (v2.0.0+)

`/api/signals?symbol=...` generates trading signals based on technical indicators,
ML predictions, and portfolio metrics:
- Buy/Sell/Hold signals derived from multiple indicator consensus
- Risk scoring combining volatility, concentration, and sector analysis
- Sentiment overlays integrating news analysis and expert signals

`/api/insights` provides comprehensive portfolio insights including:
- Identified opportunities and risks
- Sector concentration analysis
- Correlation matrices between holdings
- Recommended actions with confidence scores

### Mobile Notifications & Push (v2.0.0+)

`/api/notifications/subscribe` registers device endpoints for push notifications

`/api/notifications` configures notification preferences for:
- Price alerts (breakout/breakdown)
- Signal alerts (generated trade opportunities)
- Risk alerts (portfolio health degradation)
- News alerts (important holding developments)

### Orders API Integration (v2.0.0+)

`/api/orders/simulate?symbol=...&quantity=...&price=...` simulates order execution
without placing real trades, showing estimated impact on portfolio health.

`/api/orders/place?symbol=...&quantity=...&order_type=...` places actual orders
when:
- Signal confidence exceeds configured threshold
- Portfolio risk metrics remain within limits
- Manual override approval is provided (requires 2FA)

Orders are placed through the Upstox API with full audit logging and can be
automatically canceled if market conditions change significantly.

The **Fundamentals** tab is available for the Sombaran Portfolio. Select a
holding to load its Upstox Fundamentals data by ISIN: balance sheet, income
statement, cash flow, and corporate actions. These statements complement the
news and ratio analysis; they are informational and do not place orders.

The **Deeper analysis** tab runs only when selected. The C++ server reads the
saved `config/portfolio_news.json`, invokes `stock_alert_nlp.py` against
`config/holding.csv` in fast mode, using one news query per stock and the
lightweight scorer, then compares both signals by stock. It reports
API providers are tried first; when they return no usable articles, the
analyzer uses Google News RSS with the configured `query_suffix` context. It
reports
`Buy / review`, `Hold / review`, or `Sell / review`; these are informational
signals, not investment advice or order instructions. Every live holding is
included in the comparison. If fresh Python news is unavailable but saved
portfolio news exists, the UI identifies that saved-news fallback explicitly;
`No recent news` is shown only when neither source has usable articles.
Deeper analysis refreshes its live holdings and news comparison every five
minutes, so results remain current as the market moves from open to closed.
The local analyzer entry point is [stock_alert_nlp.py](stock_alert_nlp.py); install
its dependencies from [requirements.txt](requirements.txt) and run it from any
working directory.

After the NSE session closes, refresh the report-shaped holdings CSV with:

```cron
30 15 * * 1-5 cd /opt/portfolio_health && . $HOME/.upstox.env && ./build/portfolio_health --update-holding config/holding.csv >> /var/log/portfolio_health-holdings.log 2>&1
```

When a holding is clicked on Overview, the server also queries Upstox
Fundamentals using the holding ISIN:
`/v2/fundamentals/{isin}/profile` and
`/v2/fundamentals/{isin}/key-ratios`. The detail panel shows sector/profile
data and P/E, P/B, ROA, ROE, ROCE, and EV/EBITDA against sector benchmarks.
News and fundamentals must agree for a Buy or Sell review signal; otherwise
the result remains Hold / review.

For the terminal menu, run the binary without arguments:

```bash
./build/portfolio_health
```

Force a rebuild any time with `./run.sh --rebuild`.

---

## Build with CMake

```bash
cmake -S . -B build
cmake --build build
```

The binary is `build/portfolio_health`. Then run it directly or via CMake targets:

```bash
cmake --build build --target run        # sample offline data (no token)
cmake --build build --target run-csv    # your config/my_portfolio.csv
cmake --build build --target run-json   # your config/my_portfolio.json
cmake --build build --target run-live   # live account (needs token)
```

The standard project build uses Conan's pinned libcurl package with WebSocket
support enabled. The distribution libcurl may provide HTTP/HTTPS but omit the
WSS protocol, which prevents the live market feed from connecting.

## Build with Conan 2

Conan generates the CMake toolchain and dependency files. It builds the
project's pinned libcurl with `with_websockets=True` so the runtime supports
the `wss://` feed URL:

```bash
conan install . --output-folder=build/conan --build=missing
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=build/conan/build/Release/generators/conan_toolchain.cmake
cmake --build build
```

### Prerequisites

| Tool         | Debian/Ubuntu                      | RHEL/Fedora                 |
| ------------ | ---------------------------------- | --------------------------- |
| CMake ≥ 3.16 | `apt install cmake`                | `dnf install cmake`         |
| C++ compiler | `apt install build-essential`      | `dnf install gcc-c++`       |
| Conan 2 | `pipx install conan` | `pipx install conan` |

The CMake/Conan build supplies its own pinned libcurl with WSS enabled; a
system `libcurl-dev` package is not used by that build. The legacy Bazel build
still links the host libcurl, so use CMake/Conan when live market streaming is
required.

---

## Three Ways to Use

### 1. Your own portfolio (no token needed)

Edit [config/my_portfolio.csv](config/my_portfolio.csv) with your holdings:

```csv
symbol,quantity,average_price,last_price
INFY,50,1500.00,1525.00
RELIANCE,30,2450.00,2510.00
ITC,200,420.00,445.00
```

Only `symbol`, `quantity`, `average_price` are required. Then:

```bash
./build/portfolio_health --portfolio config/my_portfolio.csv
```

Add live prices from Upstox (needs a token and `instrument_key` per row):

```bash
export UPSTOX_ACCESS_TOKEN='eyJ...'
./build/portfolio_health --portfolio config/my_portfolio.csv --fetch-ltp
```

### 2. Live Upstox account

```bash
export UPSTOX_ACCESS_TOKEN='eyJ...'
./build/portfolio_health
```

Fetch long-term holdings and holdings news directly:

```bash
./build/portfolio_health --holdings
./build/portfolio_health --news
```

`--news` saves the filtered response to `config/portfolio_news.json`. The web UI uses the same live endpoints and filtering logic.

Get a token from the [Upstox Developer Console](https://developer.upstox.com).
Use the three environment variables in `run.sh` for live mode; see [Token setup](#token-setup) below.

### 3. Sample data (offline demo)

```bash
./build/portfolio_health --file config/sample_positions.json
```

---

## Sample Output

```
===================== Portfolio Health =====================
Score            : 63 / 100  (grade C)
Open positions   : 6  (long 6, short 0)
Winners / losers : 4 / 2

-- Exposure ------------------------------------------------
Invested capital : INR 5,34,500.00
Gross exposure   : INR 5,85,500.00
Net exposure     : INR 5,85,500.00
Top-1 concentr.  : 18.25%

-- P&L -----------------------------------------------------
Unrealised P&L   : INR   23,450.00  (+4.4%)
Realised   P&L   : INR       500.00
Total      P&L   : INR   23,950.00  (+4.5%)
============================================================
```

Add `--json` for machine-readable output.

---

## CLI Reference

```
portfolio_health [--portfolio <file>] [--file <path>]
                 [--fetch-ltp] [--raw] [--holdings] [--news]
                 [--update-holding <path>]
                 [--web] [--json]
                 [--config <path>] [--base <url>]
```

| Flag               | Meaning                                                        |
| ------------------ | -------------------------------------------------------------- |
| `--portfolio PATH` | Your own portfolio (CSV or JSON).                              |
| `--file PATH`      | Raw Upstox positions payload (JSON) — offline replay.          |
| `--fetch-ltp`      | Fill missing `last_price` from Upstox LTP (needs token + key). |
| `--raw`            | Print the raw broker payload and exit.                         |
| `--holdings`       | Fetch long-term holdings from Upstox.                          |
| `--news`           | Fetch and save news filtered to `config/holding.csv`.           |
| `--update-holding PATH` | Refresh broker values in the report-shaped holdings CSV.   |
| `--web`            | Start the browser UI on `127.0.0.1:8080`.                      |
| `--json`           | Emit analytics as JSON.                                        |
| `--config PATH`    | JSON file holding the access token (see below).                |
| `--base URL`       | Override the API base (default `https://api.upstox.com`).      |

Without `--portfolio` or `--file`, the tool queries Upstox live and needs
`$UPSTOX_ACCESS_TOKEN`.

## Web UI and Monitoring

The local C++ web server exposes:

| Route | Purpose |
|-------|---------|
| `/` | Browser dashboard |
| `/api/holdings` | Live long-term holdings JSON |
| `/api/positions` | Live open positions JSON |
| `/api/news` | News filtered to `config/holding.csv`, with sentiment and signals |
| `/api/deeper-analysis` | On-demand comparison of saved and Python news signals |
| `/api/fundamentals?symbol=SYMBOL` | On-demand four-statement fundamentals |
| `/metrics` | Prometheus text-format portfolio metrics |

The **Data health** dashboard view is on demand. It checks the holdings and
news APIs concurrently and reports loaded holdings, article coverage, news
decisions, and missing prices without adding another background polling loop.

Prometheus can scrape `http://127.0.0.1:8080/metrics`. Grafana can use Prometheus as its data source for portfolio value, total P&L, holding count, matching news article count, and `portfolio_news_review_total{action=...}`. Load [config/prometheus-alerts.yml](config/prometheus-alerts.yml) into Prometheus with an Alertmanager URL, or recreate the same expressions in Grafana Alerting.

Monitoring is implemented in the web service, not as a direct Alerts-page
button: Prometheus or Grafana scrapes `/metrics`, evaluates a rule, and then
triggers its configured notification channel.

The browser dashboard uses cached background synchronization for live updates.
The Data health
tab checks holdings, news article, decision, and missing-price counts with
parallel requests. Alert acknowledgement is stored only in the browser's
local storage and does not change broker or server data. It is not a
tick-by-tick market feed; use the Upstox market-feed WebSocket when sub-second
price streaming is required.

The C++ server keeps a shared 5-second snapshot, so simultaneous dashboard
requests reuse the same Upstox response. If a live news refresh fails, the
server filters and serves `config/portfolio_news.json` until a fresh request
succeeds, keeping the News page available across overnight token expiry.

News alerts use a transparent C++ keyword heuristic with newer articles weighted more heavily. The result combines sentiment, article agreement, and confidence to produce `Consider adding - review`, `Hold / wait`, or `Do not add - review risk`. These are not investment advice and are not connected to order placement.

### Notifications with Prometheus and Grafana

Prometheus can evaluate rules against the C++ `/metrics` endpoint, but it is
not a message-delivery service. Grafana Alerting can send matching alerts by
email or webhook. For WhatsApp, configure the Grafana webhook contact point
to call an approved provider such as Twilio WhatsApp or Meta WhatsApp Cloud
API. Keep provider credentials in Grafana or the webhook service, never in
`config/config.json` or browser JavaScript.

Typical flow:

```text
C++ /metrics -> Prometheus rule -> Grafana Alerting -> email
                                             \-> webhook -> WhatsApp provider
```

The included rules alert when `portfolio_total_pnl` falls below a limit or a
risk-review news signal exists. These notifications should ask the user to
review the article; they should not automatically buy or sell securities.

---

## Token setup

Keep the expiring credential outside JSON and export it in the process environment:

```bash
export UPSTOX_ACCESS_TOKEN='eyJ...'
./load_config.sh
```

```bash
./build/portfolio_health                                   # live account
./build/portfolio_health --portfolio config/my_portfolio.csv --fetch-ltp
```

`config/config.json` contains endpoint settings only. Refresh the environment
variable with a newly issued token before the next live session. The saved
news export provides continuity but is clearly not a fresh market feed.

---

## Documentation

| File | For |
|------|-----|
| [docs/RunSteps.md](docs/RunSteps.md) | Detailed install → build → run walkthrough |
| [docs/API_Reference.md](docs/API_Reference.md) | CLI flags, JSON schema, file formats |
| [docs/JSON_CONFIG.md](docs/JSON_CONFIG.md) | JSON credentials & automation |
| [docs/UPSTOX_TOKEN_SETUP.txt](docs/UPSTOX_TOKEN_SETUP.txt) | Getting an access token |
| [design/HighLevelDesign.md](design/HighLevelDesign.md) | Architecture & flow |
| [design/LowLevelDesign.md](design/LowLevelDesign.md) | Classes, threading, error paths |
| [design/PortfolioHealthModel.md](design/PortfolioHealthModel.md) | Health-score formula |

---

## Project Layout

```
PortfolioSense/
├── CMakeLists.txt          ← build + run targets
├── run.sh                  ← one-shot build + run
├── config/                 ← credentials, portfolios, and sample data
│   ├── my_portfolio.csv    ← your holdings (EDIT ME)
│   ├── my_portfolio.json   ← alternative JSON shape
│   ├── sample_positions.json ← offline demo payload
│   ├── config.json.example  ← JSON credential template
│   └── portfolio_news.json  ← generated filtered news (git-ignored)
├── load_config.sh          ← load token from config/config.json
│
├── include/                ← headers
├── src/                    ← implementation
│   ├── WebServer.cpp        ← localhost web UI and API routes
│   └── ...
├── third_party/nlohmann/   ← vendored nlohmann/json
├── design/                 ← design docs
└── docs/                   ← reference docs
```

---

## Technology

- **Language:** C++17
- **Build:** CMake 3.16+
- **HTTP:** libcurl (thread-safe)
- **JSON:** nlohmann/json (single-header, vendored)
- **Web server:** C++ POSIX sockets, localhost only
- **Monitoring:** Prometheus text exposition at `/metrics`

---

## FAQ

**Do I need a token?** No — start with sample data or your own CSV. A token is only needed for the live account or `--fetch-ltp`.

**How do I enter my portfolio?** Edit `config/my_portfolio.csv` (6 example stocks included).

**Windows?** Native MSYS2 UCRT64 and MSVC builds are supported; see
[the Windows build steps](../docs/RunSteps.md#windows-msys2-ucrt64). WSL2 is
also supported.

**Token expired?** Tokens are valid until 03:30 IST the next day. This application does not refresh tokens; obtain a replacement through Upstox and update `UPSTOX_ACCESS_TOKEN`. See [token setup](../docs/UPSTOX_TOKEN_SETUP.txt).

---

## License

Uses [nlohmann/json](https://github.com/nlohmann/json) (MIT) and libcurl (curl license).
Upstox® is a trademark of RKSV Securities India Pvt Ltd.
