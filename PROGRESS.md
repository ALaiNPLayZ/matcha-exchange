# Matcha — Progress Tracker (single source of truth)

**Current phase:** Phase 0 — done (built + tested); phase gate (oral exam on the two concept
notes) still to pass before Phase 1 code.
**Next up:** Phase 0 oral exam (say "quiz me"), then Phase 1 step 1: `itch-parser` feature
dossier (Plan section first), concept note on binary layouts/endianness, and the first
increment — frame the length-prefixed ITCH stream and parse `S`/`R` messages, tested against
the real file's opening bytes.

---

## Phase 0 — Bootstrap
- [x] git repo + skeleton + README stub
- [x] WSL2 toolchain proven (build + 1 test + 1 benchmark run green) — Ubuntu 24.04,
      gcc 13.3, cmake 3.28, ninja 1.11; daily loop = `tools/wsl-build.sh [test|bench]`
- [x] LOBSTER sample data downloaded and inspected (AMZN 2012-06-21 L10, hash-verified;
      269 748 messages — see ADR-003)
- [x] ITCH sample availability checked (emi.nasdaq.com) — AVAILABLE; 12302019.NASDAQ_ITCH50.gz
      downloaded (3 524 013 057 bytes, gzip -t OK); decision recorded (ADR-003)
- [x] docs seeded (concepts INDEX, features INDEX, decisions.md ADR-001..003, build-log 001)

## Phase 1 — ITCH parser + L3 book reconstruction
- [ ] Binary message parser (Add/Execute/Cancel/Delete/Replace/system events)
- [ ] Order book reconstruction from message stream
- [ ] Validation vs LOBSTER book files: zero mismatches over full day
- [ ] Parser throughput benchmark + write-up
- [ ] Phase report + oral exam passed

## Phase 2 — Matching engine
- [ ] Price-time priority core; limit/market/IOC/FOK; cancel/replace; partial fills
- [ ] Self-match prevention
- [ ] Invariant test suite (no crossed book, share conservation, FIFO per level)
- [ ] Deterministic replay test (same input → byte-identical output)
- [ ] Spec document + phase report + oral exam passed

## Phase 3 — Low-latency optimization (measured honestly)
- [ ] Baseline profile recorded BEFORE optimizing
- [ ] Data-structure work (pools, intrusive/flat layouts) with before/after benchmarks
- [ ] Lock-free SPSC queue feed→strategy; memory orderings documented
- [ ] Latency histograms p50/p99/p99.9, rdtsc methodology, coordinated-omission note
- [ ] Benchmark report in docs/reports/ + oral exam passed

## Phase 4 — Market-making strategy on replay
- [ ] Replay harness with modeled latency sweep (0µs/100µs/1ms/10ms) + queue position + fees
- [ ] A-S quoting with κ and fill-intensity estimated from data
- [ ] Finite-horizon handling: recurring closing_time AND GLFT T→∞ variant, compared
- [ ] Markout curves (t+1s/5s/30s) and adverse-selection analysis
- [ ] Research note incl. "why this P&L is still not real" + oral exam passed

## Phase 5 — Polish & publication
- [ ] Final README with architecture diagram + benchmark tables
- [ ] Two write-ups publishable (book reconstruction; latency lab notebook)

---

## Session log
| # | Date | What happened | Build-log entry |
|---|------|---------------|-----------------|
| 1 | 2026-07-19 | Phase 0 bootstrap: Ubuntu 24.04 + toolchain installed, walking skeleton green (1 test, 1 bench), LOBSTER oracle + ITCH data secured (SPEC's availability expectation was inverted — see ADR-003), ext4 mirror build workflow measured & adopted (ADR-001), docs seeded | [001](docs/build-log/001-bootstrap.md) |
