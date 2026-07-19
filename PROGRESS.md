# Matcha — Progress Tracker (single source of truth)

**Current phase:** Phase 0 — not started
**Next up:** First Session Bootstrap (see CLAUDE.md): repo init, WSL2 toolchain walking
skeleton, data downloads, seed docs.

---

## Phase 0 — Bootstrap
- [ ] git repo + skeleton + README stub
- [ ] WSL2 toolchain proven (build + 1 test + 1 benchmark run green)
- [ ] LOBSTER sample data downloaded and inspected
- [ ] ITCH sample availability checked (emi.nasdaq.com) — decision recorded
- [ ] docs seeded (concepts INDEX, decisions.md, build-log 001)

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
