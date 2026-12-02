# Scraping implementation ledger

Status: **in progress; acceptance gates have not passed**. The supplied scraping
extension pack was untracked in the initial checkout. Twelve worker branches
were merged on `scrape-integration`; this is not a completeness claim.

| Area | Existing baseline | Required change / acceptance criterion |
| --- | --- | --- |
| DocumentIR and extraction | Bounded lexical HTML tree, text, simple selectors, heuristic extraction, and JSON output. | Unify with native DOM, preserve full document information and geometry; round-trip and incremental update tests; standards fixtures. |
| Adaptive and templates | Heuristic fingerprints and sibling/positional matching. | Structural and contextual comparison, ambiguity rejection, induction from varied examples, representative regression tests. |
| Structured data and tables | Partial Microdata and RDFa; basic spanning cells. | Standards-aware item references, RDFa contexts, JSON-LD graphs, table header association and nested tables, conformance fixtures. |
| Retrieval and pipelines | Host-supplied authorization and fetch callbacks; linear byte stages. | Typed stages and actual backend integration; enforce redirect, DNS, SSRF, TLS, credentials and streaming budgets at acquisition. |
| Crawling | Lease-based scheduler and checksummed snapshots; robots/sitemap kernels exist separately. | Integrate frontier, scheduling, persistence and policies; atomic durable snapshots; RFC 9309 and bounded sitemap discovery tests. |
| Monitoring and provenance | Byte/text changes and SHA-256 lineage; primitive field validation. | Structural/semantic diffs, independently verifiable evidence, nested schemas and reuse audited cryptographic primitives. |
| Federated search | Bounded callback-based provider execution, partial-failure mask and URL deduplication. | Real provider integration, cancellation, attribution, canonicalization, ranking and provenance tests. |
| Native browser and JavaScript | Existing repository contains separate browser, DOM, script, layout, transport and binding subsystems. | Demonstrate connected, lifetime-safe dynamic execution and extraction; standards, interoperability and security testing. |
| External browser, providers and LLM | Existing Prowse, ElviScript, MuW3 and WebExtract components require integration assessment. | Authorized backend selection, isolation, source-grounded evidence, deterministic fixtures and end-to-end workflows. |
| Packaging and contracts | All 18 bounded modules are registered in the manifest and dependency strata; strict C11 and C++11 focused checks pass. | Verify ownership and error contracts across the wider scraping stack and exercise the complete repository build. |

## Baseline evidence

* `sh tests/run-scrape-kit.sh`: passed with default GCC-compatible `cc`.
* `CC=clang sh tests/run-scrape-kit.sh`: passed.
* `make check-web-primitives -j4`: six suites and 10,378 money reference cases passed.
* `make check-scrape-kit`: passed using the new focused Make target.
* Clang AddressSanitizer and UndefinedBehaviorSanitizer via
  `CC=clang CFLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all' sh tests/run-scrape-kit.sh`: passed.
* Strict C++17 inclusion of `mulib-scrape-engine.h`: **failed**, including C
  compound literals, C++-invalid control flow and implicit `void *` conversions.
* No benchmark, ThreadSanitizer, full repository suite, live interoperability, or
  end-to-end native browser/security certification is established by these tests.

The extension manual at `manual/scrape-kit-integration.md` gives detailed
baseline ownership rules and known gaps. In particular, callback transport is
not itself an SSRF/security boundary and the lexical parser is not WHATWG HTML.

## Integrated changes and verification

The worker branches improved IR attribute presence and fingerprint reflexivity;
adaptive/template path validation; repeated record and article heuristics;
table and Microdata handling; RDFa context handling; pagination and monitoring;
provenance and field validation; scheduler recovery and snapshot token fencing;
engine diagnostics and pipeline validation; federated failure reporting; robots
wildcard matching; and selector syntax rejection. See the branch history and
worker-specific regression tests for exact scope. These are incremental fixes,
not implementations of the full requirements in the ledger above.

* `make check-scrape-kit` passed with GCC/G++ and Clang/Clang++, including at
  `-O2`. This target checks all 18 headers independently and together in C++11,
  runs the C11 integration, boundary (5,000 generated inputs), and worker
  regression fixtures, and exercises a C++ engine pipeline over fixed HTML.
  Allocation-failure injection covered every allocation in a document
  replacement and a template replacement; both preserve the previous result.
  Cross-language linkage passed for federated search, scheduler and persistence
  (including memory snapshots), and provenance/validation. CTest also passed
  all four focused C++ targets.
* The same focused suite passed under Clang ASan/UBSan.
  GCC ThreadSanitizer aborted inside a provider thread; an independent minimal
  program that allocates inside a C11 `thrd_create` thread reproduced the same
  runtime crash. ThreadSanitizer coverage is therefore unverified.
* `make check-web-primitives -j4`, the scraping demo, and
  `python3 tools/stratify.py --check` passed.
* The initial repository-wide `tools/check.py` exposed a private DOM helper
  collision, which was fixed and verified by compiling both DOM implementations
  in the same translation unit in both include orders. A clean checkout at
  `988216cf` also failed `tools/check.py --no-isolation`: 685/697 focused tests
  and 5/13 combined builds passed. Failures included missing project files,
  stale notation data, and compilation/linkage failures outside the new pack.
  The matching post-fix check passed 699/711 focused tests and 5/13 combined
  builds, with the same failing check names as the clean baseline.
* MuLL's discovery inventory was regenerated and validated for the 18 headers
  without changing the legacy exports. The pinned policy and client fixtures expected
  `kernels/mune-opencode-client.h`, which had moved to `kernels/detail/`. The
  top-level include path was restored, and the OpenCode client test, offline
  example, and C++ declarations pass. The manuals check now reaches a separate
  set of missing documentation links.
* No benchmark or end-to-end live backend verification has been performed.

The transport callback must itself enforce SSRF, DNS, redirect, TLS, credential
and response streaming policy. Robots matching remains incomplete RFC 9309.
Snapshot storage is not crash-atomic or authenticated. RDFa, Microdata, CSS and
the HTML parser implement subsets; native dynamic browsing, LLM extraction,
and provider integration have not been established by these changes.
