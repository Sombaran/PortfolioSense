# SEMESTER III PROJECT PROGRESS REPORT

## A CROSS-PLATFORM SYSTEM FOR PORTFOLIO MONITORING, RISK ANALYSIS, AND DECISION SUPPORT

**Project name:** PortfolioSense  
**Submitted by:** Sombaran Gupta  
**Roll number:** [Enter roll number]  
**Programme:** M.Tech. in Cloud Computing  
**Supervisor:** [Enter supervisor's name]  
**Department/Centre:** [Enter department or centre]  
**Indian Institute of Technology Patna**  
**November 2026**

---

# EVALUATION COMMITTEE APPROVAL

## INDIAN INSTITUTE OF TECHNOLOGY PATNA

### Evaluation of the Semester III Project Progress Report

The report entitled **“A Cross-Platform System for Portfolio Monitoring, Risk Analysis, and Decision Support”**, submitted by **Sombaran Gupta**, has been reviewed by the undersigned committee.

| Name | Role | Signature | Date |
|---|---|---|---|
| [Name] | Supervisor |  |  |
| [Name] | Co-supervisor, if applicable |  |  |
| [Name] | Committee member |  |  |
| [Name] | Committee member |  |  |

---

# CERTIFICATE

This is to certify that the Semester III project progress report entitled **“A Cross-Platform System for Portfolio Monitoring, Risk Analysis, and Decision Support”**, submitted by **Sombaran Gupta**, records project work carried out under my supervision as part of the requirements of the M.Tech. programme in Cloud Computing at the Indian Institute of Technology Patna.

The work described in this report has not been submitted to another institution for a degree or diploma. Sources used in preparing the report are acknowledged in the text and references.

**Supervisor:** [Enter supervisor's name]  
**Signature:** ______________________________  
**Date:** ______________________________

---

# DECLARATION

I declare that the project work described in this report was carried out by me under the general supervision of my project supervisor. This report has not been submitted to another institution for a degree or diploma.

I have acknowledged material from other sources through citations and references and have followed the academic and ethical guidelines of the Indian Institute of Technology Patna.

**Sombaran Gupta**  
**Roll number:** [Enter roll number]  
**Signature:** ______________________________  
**Date:** ______________________________

---

# ACKNOWLEDGEMENTS

I express my sincere gratitude to **[Supervisor's name]** for guidance and feedback during the development of PortfolioSense. I thank the faculty of the M.Tech. Cloud Computing programme at the Indian Institute of Technology Patna for the academic foundation supporting this work. I am also grateful to my colleagues, friends, and family for their encouragement.

---

# CONTENTS

Replace each `TBD` with the final page number after pagination in the institute's thesis template.

| CONTENTS | Page |
|---|---:|
| Evaluation Committee Approval | TBD |
| Certificate | TBD |
| Declaration | TBD |
| Acknowledgements | TBD |
| List of Tables | TBD |
| List of Figures | TBD |
| List of Abbreviations | TBD |
| Abstract | TBD |
| **CHAPTERS** |  |
| [1. INTRODUCTION](#chapter-1-introduction) | TBD |
| &nbsp;&nbsp;1.1 Background | TBD |
| &nbsp;&nbsp;1.2 Problem Statement | TBD |
| &nbsp;&nbsp;1.3 Objectives | TBD |
| &nbsp;&nbsp;1.4 Scope and Limitations | TBD |
| &nbsp;&nbsp;1.5 Research Questions | TBD |
| &nbsp;&nbsp;1.6 Organization of the Report | TBD |
| [2. BACKGROUND AND RELATED WORK](#chapter-2-background-and-related-work) | TBD |
| &nbsp;&nbsp;2.1 Portfolio Risk and Diversification | TBD |
| &nbsp;&nbsp;2.2 Technical Indicators | TBD |
| &nbsp;&nbsp;2.3 Broker Data and Application Boundaries | TBD |
| &nbsp;&nbsp;2.4 AI-Assisted Analysis | TBD |
| &nbsp;&nbsp;2.5 Research Gap and Project Contribution | TBD |
| [3. SYSTEM DESIGN AND METHODOLOGY](#chapter-3-system-design-and-methodology) | TBD |
| &nbsp;&nbsp;3.1 System Overview | TBD |
| &nbsp;&nbsp;3.2 Component Responsibilities | TBD |
| &nbsp;&nbsp;3.3 Technology and Build Approach | TBD |
| &nbsp;&nbsp;3.4 Security and Safety Principles | TBD |
| &nbsp;&nbsp;3.5 Evaluation Method | TBD |
| [4. IMPLEMENTATION](#chapter-4-implementation) | TBD |
| &nbsp;&nbsp;4.1 Repository Implementation | TBD |
| &nbsp;&nbsp;4.2 Build and Runtime Organization | TBD |
| &nbsp;&nbsp;4.3 Data and Analysis Flow | TBD |
| &nbsp;&nbsp;4.4 Current Safety Boundary | TBD |
| [5. SEMESTER III PROGRESS](#chapter-5-semester-iii-progress) | TBD |
| &nbsp;&nbsp;5.1 Challenges | TBD |
| &nbsp;&nbsp;&nbsp;&nbsp;5.1.1 Cross-Platform Behaviour | TBD |
| &nbsp;&nbsp;&nbsp;&nbsp;5.1.2 External Data Availability | TBD |
| &nbsp;&nbsp;&nbsp;&nbsp;5.1.3 Analytical Transparency | TBD |
| &nbsp;&nbsp;&nbsp;&nbsp;5.1.4 Responsible Contextual Analysis | TBD |
| [6. EVALUATION PLAN AND PRELIMINARY DISCUSSION](#chapter-6-evaluation-plan-and-preliminary-discussion) | TBD |
| [7. CONCLUSION AND SEMESTER IV WORK PLAN](#chapter-7-conclusion-and-semester-iv-work-plan) | TBD |
| &nbsp;&nbsp;7.1 Conclusion | TBD |
| &nbsp;&nbsp;7.2 Semester IV Work Plan | TBD |
| &nbsp;&nbsp;7.3 Expected Outcome | TBD |
| [References](#references) | TBD |

## LIST OF TABLES

- Table 4.1: Principal implementation components
- Table 5.1: Semester III progress summary
- Table 6.1: Planned evaluation measures
- Table 7.1: Semester IV work plan

## LIST OF FIGURES

No figures are included in this draft. Add a numbered list when the architecture diagram or other figures are inserted.

## LIST OF ABBREVIATIONS

| Abbreviation | Meaning |
|---|---|
| API | Application Programming Interface |
| CMake | Cross-platform build-system generator |
| LLM | Large Language Model |
| NLP | Natural Language Processing |
| REST | Representational State Transfer |
| TLS | Transport Layer Security |
| UI | User Interface |
| WebSocket | Full-duplex communication protocol over a single connection |

---

# ABSTRACT

PortfolioSense is a cross-platform application for monitoring an investment portfolio and presenting portfolio and market information through a local browser interface. This Semester III report documents the motivation, design, implementation status, and evaluation plan for the project. The current repository contains a C++17 application with platform adapters, authenticated and read-only Upstox access, live market-data streaming, portfolio-health calculations, technical indicators, alerts, and browser-based reporting. A Python component supports news and company-context analysis. The project uses modular components to separate external communication, portfolio processing, analysis, and presentation.

The system is intended to support user review rather than to provide autonomous financial advice or execute trades. Semester III work established the application architecture and cross-platform build and runtime foundations. The next phase will strengthen reproducible evaluation, document the analytical measures, and examine whether a constrained, evidence-grounded language-model workflow can explain portfolio conditions without bypassing deterministic checks. No performance or predictive-accuracy results are claimed in this progress report.

**Keywords:** Portfolio monitoring, portfolio risk, decision support, C++, Upstox, explainability, cross-platform software.

**Student:** Sombaran Gupta  
**Supervisor:** [Enter supervisor's name]

---

# CHAPTER 1: INTRODUCTION

## 1.1 Background

Online investment services make market information and portfolio access widely available. However, an investor must still interpret holdings collectively: a collection of individually performing securities can leave the overall portfolio concentrated or exposed to correlated losses. Portfolio theory therefore treats allocation and risk as portfolio-level concerns rather than as a list of independent security returns.<sup>1</sup>

PortfolioSense is a software project that brings portfolio information, market updates, analytical indicators, alerts, and contextual information into one local dashboard. Its purpose is to make the data and analytical evidence easier to inspect; it does not guarantee returns or replace professional financial advice.

## 1.2 Problem Statement

Investors often move between separate services to inspect holdings, market prices, news, and alerts. This fragmented workflow makes it difficult to assess portfolio exposure and understand why an alert was raised. A decision-support application should consolidate these views while keeping its inputs, calculations, limitations, and external-service dependencies clear.

This project addresses the engineering problem of building a maintainable, cross-platform application that obtains authorised portfolio and market data, processes it consistently, and presents useful analysis without exposing broker credentials to the browser or granting an AI component unrestricted authority.

## 1.3 Objectives

1. Build a cross-platform portfolio-monitoring application using C++17.
2. Provide authenticated, read-only access to supported Upstox portfolio and market-data services.
3. Process saved and live portfolio data through a common analysis workflow.
4. Present portfolio health, market information, news context, and alerts in a browser-based interface.
5. Keep credentials and broker requests on the server side and validate external communication.
6. Establish tests and a reproducible evaluation plan for calculation correctness, reliability, and usability.
7. Investigate an optional, constrained AI explanation workflow as future work.

## 1.4 Scope and Limitations

The current scope includes portfolio and market-data monitoring, portfolio-health analysis, technical indicators, news-context analysis, alerts, and browser-based reporting. The live-data and news features depend on network availability, provider permissions, and the continued availability of external APIs.

The dashboard is a decision-support tool. Autonomous order execution is not a project objective. Historical prices and technical indicators cannot establish future performance, and sentiment or language-model outputs may be incomplete or incorrect. A future AI feature must remain subordinate to validated data, deterministic controls, and user review.

## 1.5 Research Questions

1. How can portfolio calculations, live broker data, and contextual information be combined in a cross-platform application while keeping sensitive credentials server-side?
2. How can portfolio alerts and explanations expose the underlying data and rules so that users can assess their relevance?
3. Can a constrained language-model workflow produce evidence-grounded explanations without making unsupported financial claims or initiating consequential actions?

## 1.6 Organization of the Report

Chapter 2 describes the relevant concepts and research direction. Chapter 3 presents the system design and methodology. Chapter 4 records the implementation visible in the project repository. Chapter 5 summarizes Semester III progress. Chapter 6 defines the evaluation plan and distinguishes planned measurements from observed results. Chapter 7 concludes with the Semester IV work plan.

---

# CHAPTER 2: BACKGROUND AND RELATED WORK

## 2.1 Portfolio Risk and Diversification

Portfolio analysis considers both the return of individual assets and how exposures combine. Diversification can reduce concentration in a single holding, but it does not eliminate market risk. PortfolioSense therefore presents portfolio-level information as decision support rather than reducing risk to one unexplained score. Markowitz's portfolio-selection framework provides the foundational motivation for considering allocation and risk together.<sup>1</sup>

Performance measures also need careful interpretation. A return measure alone does not describe the risk taken to obtain that return; risk-adjusted measures such as the Sharpe ratio are one possible analytical tool, subject to their assumptions and the quality of the input data.<sup>2</sup> The current report does not claim that a complete or validated risk-adjusted performance model has been evaluated.

## 2.2 Technical Indicators

Technical indicators transform historical price observations into values that can help describe momentum or trend conditions. They are derived from past data and can lag or produce false signals; they should not be presented as reliable predictions in isolation. Wilder's work is a commonly cited source for several indicators used in technical analysis.<sup>3</sup>

PortfolioSense includes a technical-indicator component. The specific indicator definitions, input windows, missing-data behaviour, and validation cases should be documented alongside the final experimental results.

## 2.3 Broker Data and Application Boundaries

Broker APIs provide account and market information subject to provider authentication, permissions, rate limits, and service availability. PortfolioSense integrates with the Upstox API and keeps authenticated access within the application service rather than exposing credentials to browser code.<sup>4</sup> These external dependencies make explicit error reporting, data freshness, and safe handling of unavailable or stale data essential evaluation concerns.

## 2.4 AI-Assisted Analysis

Language models can interpret and summarize information, while tool-using approaches allow a model to request bounded observations or calculations as part of a workflow. ReAct is one example of a research approach that interleaves reasoning with actions.<sup>5</sup> For this project, such a workflow is proposed for future explanation and retrieval tasks only. Numerical portfolio measures should continue to come from deterministic application components, and any generated explanation must be checked against its evidence and shown for user review.

## 2.5 Research Gap and Project Contribution

The project explores an integrated implementation of portfolio monitoring, broker data access, local browser reporting, and contextual news analysis in a cross-platform application. Its intended contribution is an inspectable software workflow in which analytical modules remain separate from external data acquisition and user presentation. The project will evaluate this contribution through documented test cases and measurements rather than through unsupported claims of investment performance.

---

# CHAPTER 3: SYSTEM DESIGN AND METHODOLOGY

## 3.1 System Overview

PortfolioSense is organized as a local application with a C++ core, platform-specific adapters, external data clients, analytical components, and a browser UI. The intended data flow is:

1. Load configuration and obtain authorised access to required services.
2. Retrieve portfolio snapshots and market information, or load saved portfolio data.
3. Validate and normalize the available data.
4. Calculate portfolio-health measures and technical indicators.
5. Prepare news context and alerts where the relevant services are configured.
6. Present the results, errors, and data freshness to the user.

The live Upstox integration is read-only. Source files for order-related interfaces do not imply that trade submission is enabled or within the report's scope.

## 3.2 Component Responsibilities

- **HTTP and broker clients:** communicate with external services and handle responses.
- **Streaming client:** receive live market updates.
- **Portfolio loader and health analysis:** normalize holdings and calculate portfolio-level information.
- **Technical indicators and signal generation:** derive analytical values and alert conditions.
- **Python news analysis:** obtain and process company or news context when configured.
- **Web server and browser UI:** serve the local dashboard and display portfolio, analysis, news, and operational information.
- **Platform adapters:** isolate operating-system-specific runtime behaviour.
- **Security and logging utilities:** support input checks, secure communication, and diagnostics that avoid exposing credentials.

## 3.3 Technology and Build Approach

The core application uses C++17. The repository includes CMake and Bazel build definitions, Conan dependency configuration, JSON processing, and platform-specific adapters for Windows, Linux, and macOS. CMake and Conan provide established mechanisms for configuring builds and dependencies across environments.<sup>6,7</sup>

The project also includes a Python component for news and language-processing tasks. This separation allows the core application and contextual analysis to evolve independently while preserving a defined interface between them.

## 3.4 Security and Safety Principles

- Keep broker credentials out of source control, browser code, and routine logs.
- Use authenticated, read-only broker access for portfolio monitoring.
- Retain TLS certificate verification and restrict external requests to expected services.
- Validate external data before using it in calculations or displaying conclusions.
- Report missing, stale, or unavailable data rather than presenting it as current.
- Do not allow generated text to override deterministic controls.
- Require human review for any future consequential operation; autonomous trading is outside the scope of this project.

## 3.5 Evaluation Method

Evaluation will use repeatable reference inputs for calculations, automated tests for component behaviour, and recorded observations for builds and runtime behaviour. Any live-service evaluation must record the test date, environment, provider availability, and relevant account permissions. No live trading or financial-return claims are part of the planned evaluation.

---

# CHAPTER 4: IMPLEMENTATION

## 4.1 Repository Implementation

The repository identifies PortfolioSense version 2.0.81 and contains the C++ application, browser-serving components, Python news-analysis code, build definitions, configuration examples, and test files. Table 4.1 summarizes the principal implementation areas. The presence of source code documents implementation artifacts; it is not, by itself, evidence that every feature has passed end-to-end testing.

**Table 4.1: Principal implementation components**

| Area | Implementation recorded in the repository |
|---|---|
| Core application | C++17 application and reusable core library |
| Platform support | Windows, Linux, and macOS adapter implementations |
| Build and dependencies | CMake, Bazel, and Conan configuration |
| Broker and market data | Upstox client, HTTP communication, and live WebSocket client |
| Portfolio analysis | Portfolio loader, portfolio-health, technical-indicator, and signal components |
| Browser experience | Local web server and dashboard for overview, news, alerts, analysis, fundamentals, and operations |
| Contextual analysis | Python news and company-context processing |
| Tests | C++ security tests and Python tests for analysis and web logging |

The project documentation describes Upstox access as authenticated, server-side, and read-only. The dashboard also includes operational diagnostics and status information. The Python component supports news-related analysis; it should not be described as a validated financial-prediction model.

## 4.2 Build and Runtime Organization

CMake defines the C++ targets and test integration. Bazel build files are also present. The project selects platform adapters at build time and links common libraries for HTTP communication, JSON processing, and threading. Build portability should be reported only for operating systems and toolchain versions actually tested.

## 4.3 Data and Analysis Flow

The application can process saved portfolio data as well as data obtained from supported live services. Portfolio-health and technical-analysis components are separated from the communication clients so that calculations can be tested independently. The final report should document the definitions and assumptions of each displayed measure, including the treatment of missing prices, stale data, and invalid positions.

## 4.4 Current Safety Boundary

Broker credentials remain on the application side of the browser boundary, and the documented stock-data access is read-only. An order-related source module is present in the repository, but the project documentation states that broker order operations are not enabled as successful actions. Accordingly, this report treats order execution as excluded from scope rather than as an implemented user capability.

---

# CHAPTER 5: SEMESTER III PROGRESS

Table 5.1 records progress based on the current repository and project documentation. “Implemented” refers to the presence of the described project component; it does not imply independent operational verification.

**Table 5.1: Semester III progress summary**

| Work area | Semester III progress | Status |
|---|---|---|
| Requirements and scope | Defined portfolio monitoring, analysis, security boundaries, and decision-support scope | Documented |
| Cross-platform foundation | C++17 core and Windows, Linux, and macOS adapters are present | Implemented; platform-specific validation to be recorded |
| Build infrastructure | CMake and Bazel definitions and Conan configuration are present | Implemented; report exact tested configurations |
| Broker integration | Authenticated server-side Upstox access is documented as read-only | Implemented; live-service results not reported here |
| Live market data | WebSocket client and live quote workflow are documented | Implemented; reliability measurements remain |
| Portfolio analysis | Portfolio loading and portfolio-health components are present | Implemented; analytical assumptions require final documentation |
| Dashboard and alerts | Local browser reporting and alert-related components are present | Implemented; usability and reliability evaluation remain |
| News context | Python news and company-context processing is present | Implemented; output quality has not been established here |
| Automated tests | C++ security tests and Python test files are present | Test outcomes and coverage are not reported here |
| Agentic AI explanations | Bounded, evidence-grounded workflow described as a research direction | Future work |
| Autonomous trade execution | Not part of the project scope | Excluded |

## 5.1 Challenges

### 5.1.1 Cross-Platform Behaviour

Compilers, operating-system APIs, and dependency packages differ between platforms. Each supported build should be recorded with its operating system, compiler, dependency configuration, and test outcome rather than inferred from the existence of an adapter.

### 5.1.2 External Data Availability

Live data depends on authentication, account permissions, network conditions, API limits, and provider availability. The dashboard must distinguish current data from stale data and surface failures without presenting a success-shaped fallback.

### 5.1.3 Analytical Transparency

A summary value or alert is useful only when its input data and calculation can be understood. Indicator windows, portfolio-health rules, thresholds, and data timestamps need to accompany the final results.

### 5.1.4 Responsible Contextual Analysis

News classification and generated explanations can be noisy or misleading. They should be presented as context, with source and timestamp information where available, and must not be conflated with validated predictions or personalised financial advice.

---

# CHAPTER 6: EVALUATION PLAN AND PRELIMINARY DISCUSSION

The project repository contains test code, but this report does not assert test pass counts, performance figures, predictive accuracy, or successful operation on every supported platform. These results should be added only after the corresponding tests have been run and documented. Table 6.1 defines the measurements planned for the next phase.

**Table 6.1: Planned evaluation measures**

| Evaluation area | Evidence to collect |
|---|---|
| Calculation correctness | Results for documented reference portfolios and edge cases |
| Build portability | Build and test outcome by operating system, compiler, and configuration |
| API handling | Behaviour for successful requests, authentication failures, rate limits, timeouts, and malformed responses |
| Streaming reliability | Reconnection outcome, stale-data handling, and duplicate-update behaviour |
| Dashboard responsiveness | Measured response times under a defined local test setup |
| News analysis | Source availability, missing-data behaviour, and manually reviewed sample outputs |
| Alerts | Correct triggering, duplicate handling, and displayed evidence for each condition |
| Security boundary | Confirmation that credentials remain server-side and are absent from routine logs |
| Future AI workflow | Evidence support, unsupported-claim rate, and adherence to human-review controls |

Preliminary inspection of the repository confirms that the implementation is divided into communication, analysis, platform, and presentation components. This modular organization supports focused testing. It does not establish that the calculations are accurate or that the system improves investment outcomes; those questions require controlled tests and documented results.

---

# CHAPTER 7: CONCLUSION AND SEMESTER IV WORK PLAN

## 7.1 Conclusion

Semester III established a substantial software foundation for PortfolioSense: a C++17 application, cross-platform adapters, build configurations, authenticated read-only broker access, live market-data support, portfolio-analysis components, a local dashboard, Python-based news context, and test code. This report distinguishes those repository artifacts from results that still require measurement.

The principal work remaining is to document and validate analytical definitions, collect reproducible build and test results, assess the handling of external-service failures and stale data, and evaluate whether contextual analysis is useful and understandable. An agentic AI explanation workflow remains a research proposal, not a completed feature.

## 7.2 Semester IV Work Plan

The planned activities and their expected evidence are summarized in Table 7.1.

**Table 7.1: Semester IV work plan**

| Phase | Planned work | Expected evidence |
|---|---|---|
| 1 | Document portfolio-health and indicator definitions | Equations, assumptions, and reference test cases |
| 2 | Expand unit and integration testing | Test results with environment and outcome recorded |
| 3 | Verify supported platform builds | Build and test matrix for available environments |
| 4 | Evaluate API and streaming failure handling | Repeatable results for failure and recovery cases |
| 5 | Review dashboard alerts and news-context outputs | Annotated examples and usability observations |
| 6 | Prototype constrained AI explanations, if approved | Evidence-linked outputs with human-review controls |
| 7 | Consolidate findings and limitations | Results chapter with reproducible measurements |
| 8 | Complete the thesis and demonstration | Institute-formatted report and final demonstration |

## 7.3 Expected Outcome

The expected outcome is a tested, cross-platform portfolio-monitoring application that presents portfolio and market information with clear data freshness, interpretable calculations, and explicit limitations. Any future AI-assisted explanation should be grounded in retrieved evidence and must not initiate autonomous financial actions.

---

# REFERENCES

1. H. Markowitz, “Portfolio Selection,” *The Journal of Finance*, vol. 7, no. 1, pp. 77–91, 1952. doi: 10.1111/j.1540-6261.1952.tb01525.x.
2. W. F. Sharpe, “The Sharpe Ratio,” *The Journal of Portfolio Management*, vol. 21, no. 1, pp. 49–58, 1994. doi: 10.3905/jpm.1994.409501.
3. J. Welles Wilder, *New Concepts in Technical Trading Systems*. Greensboro, NC: Trend Research, 1978.
4. Upstox, “Upstox Developer API Documentation,” n.d. Available: https://upstox.com/developer/api-documentation/. Accessed: November 30, 2026.
5. S. Yao et al., “ReAct: Synergizing Reasoning and Acting in Language Models,” in *International Conference on Learning Representations (ICLR)*, 2023. Available: https://arxiv.org/abs/2210.03629.
6. Kitware, “CMake Documentation.” Available: https://cmake.org/cmake/help/latest/. Accessed: November 30, 2026.
7. Conan, “Conan 2 Documentation.” Available: https://docs.conan.io/2/. Accessed: November 30, 2026.

---

## FORMATTING AND SUBMISSION NOTES

- This Markdown file is a content draft; apply the institute's thesis template when preparing the final paginated document.
- The IIT Patna thesis manual specifies A4 paper, 12-point Times New Roman or Arial body text, 1.5 line spacing, and centered bottom page numbers; apply the specified margins and title-page layout in the final document.
- Use uppercase, centered chapter and section titles in the formatted submission. Begin each chapter on a new page.
- Maintain the manual's sequential numeric citation style, with citations in superscript and the reference list in order of first citation.
- Number tables and figures by chapter (for example, Table 4.1); cite each item in the text before it appears.
- Replace every square-bracketed personal-information field and add committee details only after confirmation.
- Update implementation statuses and add measured test results only after verifying them.
