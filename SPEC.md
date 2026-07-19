# Project 1 — "Matcha": Low-Latency Exchange & Market-Making Stack (C++20)

**Covers:** Quant Developer (primary), Quant Trader (secondary)
**Language/stack:** C++20 on Linux (WSL2 on your Windows box), CMake, Catch2/GoogleTest,
Google Benchmark, perf/VTune, Python for analysis notebooks.
**Duration estimate:** ~5–6 months at ~10 focused hrs/week. No rush — depth beats speed.

## Why this project (evidence-linked)

The verified QD interview syllabus (see `../../research/verified-findings.md`) — atomics &
memory orderings, lock-free SPSC queues, false sharing, cache-friendly layout, object-lifetime
reasoning, memory pools, SoA/AoS, branch prediction — is **exactly the skill set this project
forces you to exercise for months**. The project is not a résumé line that sits beside interview
prep; it *is* the interview prep, with artifacts to show. The market-making phase then gives you
trader-interview vocabulary (inventory risk, adverse selection, queue position, markouts) earned
from your own data. Verified credibility rule: **honest measurement rigor separates credible from
toy** — every phase below ends in a measured, written result.

## Architecture (target end-state)

```
 ITCH 5.0 file ──► Feed Handler ──► Order Book Engine ──► Market Data Bus (lock-free)
                    (binary parser)   (L3 reconstruction)        │
                                                                 ▼
 Strategy (A-S/GLFT market maker) ──► Order Gateway ──► Matching Engine (price-time priority)
        ▲                                                        │
        └────────────── fills, book updates, latency model ◄─────┘
                          Simulation Clock (deterministic replay, modeled latency + queue position)
```

## Phases

### Phase 1 — ITCH parser + L3 book reconstruction (~4 weeks)
- Parse NASDAQ TotalView-ITCH 5.0 binary messages (Add/Execute/Cancel/Delete/Replace, system
  events) from Nasdaq's free sample files (emi.nasdaq.com — verify availability at kickoff;
  fallback: LOBSTER message files, verified free: 2012-06-21 AMZN/AAPL/GOOG/INTC/MSFT).
- Reconstruct the full limit order book; validate against LOBSTER's own book snapshots
  (they publish both message and book files — a built-in correctness oracle).
- **Deliverable:** parser throughput benchmark (msgs/sec), book-state diff test = zero
  mismatches over a full day, short write-up.

### Phase 2 — Matching engine (~4 weeks)
- Price-time priority; limit/market/IOC/FOK + cancel/replace; partial fills; self-match prevention.
- Deterministic: same input stream → byte-identical output. Property-based tests + replay tests.
- **Deliverable:** spec document + invariant test suite (e.g., no crossed book after any event,
  conservation of shares) — interviewers love invariants.

### Phase 3 — Make it fast, measured honestly (~6 weeks) ← the QD payload
- Data-structure work: intrusive containers, flat price-level arrays vs maps, pooled orders,
  SoA layouts. Benchmark each choice — keep a lab notebook of before/after numbers.
- Concurrency: lock-free SPSC ring buffer between feed handler and strategy thread; pinned
  threads, busy-spin; understand and document the memory orderings you chose and why.
- Measurement discipline: rdtsc-based timestamping, latency histograms (p50/p99/p99.9, never
  averages), coordinated-omission awareness, perf stat cache-miss/branch-miss counters.
- **Deliverable:** a benchmark report: wire-to-book and wire-to-order latency distributions,
  throughput, and a "methodology & limitations" section (what a home rig can't measure).

### Phase 4 — Market-making strategy on replayed data (~6 weeks) ← the QT payload
Implements the verified credibility rubric:
- Avellaneda-Stoikov quoting: reservation price `r = s − qγσ²(T−t)`, spread
  `γσ²(T−t) + (2/γ)ln(1+γ/κ)`; **estimate κ (and fill-intensity α) from the order-book data**
  (Hummingbot-style trading-intensity estimator), never hard-code.
- Handle the finite-horizon problem: implement both recurring `closing_time` recalibration AND
  the Guéant–Lehalle–Fernandez-Tapia infinite-horizon asymptotics; compare.
- Simulation realism (this is what makes it credible): modeled exchange latency (sweep it:
  0µs/100µs/1ms/10ms), queue-position tracking for your resting orders, maker/taker fees,
  adverse-selection measurement via markout curves (P&L at t+1s/5s/30s after each fill).
- Extensions if hungry: Cartea-Jaimungal with order-flow-imbalance signal; inventory constraints.
- **Deliverable:** a research note with P&L under each friction level, markout analysis, and an
  explicit **"why this P&L is still not real"** section (fill model limits, one day of 2012 data,
  no competition). Verified finding: honest flagging of these limits IS the credibility signal.

### Phase 5 — Polish & publication (~2 weeks)
- Clean README with architecture diagram, benchmark tables, and the two write-ups.
- Optional: 2 technical blog posts (book reconstruction; latency lab notebook). Public artifacts
  give interviewers something to probe — and give you rehearsed stories.

## Honesty guardrails (from refuted claims)
- Never claim the sim P&L is achievable. Never present averages as latency. Never claim
  "production-grade" — say "exchange-simulator with measured x/y/z".
- The project does not guarantee resume screens (that claim was refuted 0-3); its purpose is
  skill-building with proof, and interview material you can defend to arbitrary depth.

## Milestone log
| Date | Milestone | Evidence |
|------|-----------|----------|
| | Phase 1 parser passes book-diff oracle | |
| | Phase 2 invariants suite green | |
| | Phase 3 benchmark report v1 | |
| | Phase 4 research note v1 | |
