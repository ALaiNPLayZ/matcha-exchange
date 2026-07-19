# Decision log (ADRs)

Format per entry: context → options → choice → why. Newest at the bottom.

---

## ADR-001 — Build host: WSL2 Ubuntu 24.04, sources stay on the Windows drive (for now)

**Date:** 2026-07-19 · **Status:** superseded same day — trigger fired, option 2 adopted (see outcome below)

**Context.** Code lives at `D:\Quant prep\projects\project-1-exchange` (Windows-visible, per
CLAUDE.md). We need Linux for `perf`, thread pinning, and sane benchmarking. The machine had
WSL2 but no general-purpose distro (only `docker-desktop`).

**Options.**
1. Build in WSL2 directly on `/mnt/d/...` (9P filesystem bridge).
2. Mirror to a WSL-native clone (`~/matcha` inside ext4) via git; treat WSL as build host.
3. Native Windows toolchain (MSVC/clang-cl).

**Choice.** Install Ubuntu 24.04; start with option 1; **switch to option 2 the moment a
clean-configure+build of the walking skeleton exceeds ~60 s or incremental builds feel
sluggish** — /mnt/d file I/O goes through 9P and is known to be slow for many-small-file
workloads like C++ builds. Option 3 rejected: no `perf`, different memory model toolchain
story, and the QD interview context is Linux.

**Why.** Simplest thing that can possibly work, with a pre-agreed measurable trigger for the
known risk instead of prematurely adding a two-repo workflow. Benchmarking runs (Phase 3) will
happen from a WSL-native path regardless — filesystem noise must not pollute latency numbers.

**Outcome (same day).** The trigger fired on the very first build: clean configure+build on
`/mnt/d` took 2 m 23.7 s (> 60 s), no-op builds 2.8 s. Measured the alternative before
switching (numbers in build-log 001): WSL ext4 gives 0.042 s no-op (67×), 2.7 s incremental
(3.7×), 1 m 17.6 s clean (1.9×). **Adopted:** sources remain canonical on `D:` (editing, git
history); every build rsyncs the tree to `~/matcha` (ext4) and builds there —
`tools/wsl-build.sh [test|bench]` is the one-command loop. Large data files stay on `/mnt/d`
(sequential streaming is the 9P-friendly access pattern; revisit if Phase 1 replay measures
it as a bottleneck) and are found via `$MATCHA_DATA`.

---

## ADR-002 — Test/bench frameworks: Catch2 v3 + Google Benchmark via CMake FetchContent, pinned tags

**Date:** 2026-07-19 · **Status:** accepted

**Context.** Engineering rules fix Catch2 for tests and Google Benchmark for perf; dependency
policy is "near zero, build the machinery ourselves". We still need a way to obtain these two.

**Options.**
1. CMake `FetchContent` with pinned release tags.
2. System packages (`apt install catch2 libbenchmark-dev`).
3. Git submodules. 4. Vendored copies in-tree.

**Choice.** FetchContent, pinned to exact release tags (Catch2 v3.7.1, benchmark v1.9.1),
downloaded at configure time and cached in the build dir.

**Why.** Reproducible (exact tags, not whatever apt ships), self-contained (a fresh clone +
CMake is enough), no submodule ceremony, nothing vendored to maintain. Network is needed only
at first configure. These are the only two external dependencies besides the toolchain; fmt
may join later if genuinely useful.

---

## ADR-003 — Market data: real ITCH from Nasdaq + LOBSTER oracle from a hash-verified mirror

**Date:** 2026-07-19 · **Status:** accepted

**Context.** SPEC Phase 1 wants ITCH 5.0 parsing (source: emi.nasdaq.com, "verify at
kickoff"), with the LOBSTER free sample as the "verified free" fallback, and wants book
reconstruction validated against LOBSTER's orderbook files. At kickoff the situation was the
*reverse* of SPEC's expectation:

- **emi.nasdaq.com is up** — `https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/` lists 15 full-day
  `NASDAQ_ITCH50.gz` captures (2018–2020).
- **lobsterdata.com no longer offers the free samples.** The site is now a React SPA whose
  only sample flow is book-owner-gated (proof of purchase + institutional email, manual
  approval). The old direct URLs return the SPA shell; the Wayback Machine has no capture of
  the sample zips; `data.lobsterdata.com` (indexed by search engines) no longer resolves.

**Options for the oracle data.** (1) LOBSTER's gated request flow — human approval, academic
email required, days of latency, likely refusal for a personal project. (2) Community mirrors
of the classic sample: Hugging Face dataset `totalorganfailure/lobster-data` (all 5 tickers,
all depths). (3) Skip the oracle and validate by invariants only — rejected, the row-by-row
diff is Phase 1's whole correctness story.

**Choice.**
- ITCH: downloaded `12302019.NASDAQ_ITCH50.gz` (2019-12-30, 3 524 013 057 bytes) from
  emi.nasdaq.com — a real full-day, all-symbols TotalView-ITCH 5.0 capture. Phase 1 parses
  this for real.
- Oracle: AMZN 2012-06-21 level-10 message+orderbook CSVs from the Hugging Face mirror,
  integrity-checked: downloaded bytes' SHA-256 match the repo's Git-LFS OIDs exactly —
  message file `c85a75b51f3616a683f825c2e03f984535e9329a8be5ab12325130d32223a2c5`
  (11 248 750 B, 269 748 rows), orderbook file
  `decfe952b3fa06c9922dc8fba763a37a0fb032d4231767997e4abf2aa0d29b50` (63 216 242 B).

**Why / honesty note.** The mirror is not the official source; we mitigate by (a) recording
hashes here so the exact bytes are pinned and reproducible, and (b) noting that the oracle
diff is *self-checking*: message and orderbook files must stay mutually consistent for
269 748 consecutive rows — corruption or tampering would surface as diff mismatches, which is
precisely what the test detects. Data is never committed (`data/` gitignored); this ADR is
the provenance record. Note the vintage gap: book logic is validated on 2012 data, parser
runs on 2019 data — fine, since the two deliverables are independent.
