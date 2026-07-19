# Matcha — an exchange simulator with measured latency

A from-scratch NASDAQ-style exchange stack in C++20, built as a learning project:
ITCH 5.0 feed parsing → L3 limit-order-book reconstruction → price-time-priority matching
engine → honest low-latency optimization → an Avellaneda-Stoikov market-making strategy on
deterministically replayed historical data.

**Status: Phase 0 (bootstrap).** See [PROGRESS.md](PROGRESS.md) for the current state and
[SPEC.md](SPEC.md) for the full plan.

```
 ITCH 5.0 file ──► Feed Handler ──► Order Book Engine ──► Market Data Bus (lock-free)
                    (binary parser)   (L3 reconstruction)        │
                                                                 ▼
 Strategy (A-S market maker) ──► Order Gateway ──► Matching Engine (price-time priority)
        ▲                                                        │
        └────────────── fills, book updates, latency model ◄─────┘
```

## Principles

- **Correctness before speed** — book reconstruction is validated against LOBSTER's published
  book snapshots (zero mismatches over a full day) before any optimization happens.
- **Measured honestly** — latency is reported as distributions (p50/p99/p99.9) with
  methodology and limitations, never bare averages; every optimization claim carries a
  before/after benchmark.
- **Determinism** — same input stream → byte-identical output, fixed seeds everywhere.
- **Near-zero dependencies** — Catch2 (tests) and Google Benchmark (perf) only; the point is
  building the machinery ourselves.
- **Documented as it grows** — [docs/concepts/](docs/concepts/INDEX.md) explains every idea
  used, [docs/features/](docs/features/INDEX.md) dossiers every component,
  [docs/decisions.md](docs/decisions.md) records every design choice,
  [docs/build-log/](docs/build-log/) records every step.

## Building

Linux (WSL2 Ubuntu on this machine), gcc-13+/clang-17+, CMake ≥3.25, Ninja:

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/bench/matcha_bench          # Google Benchmark suite
```

On this repo's own dev machine the sources live on the Windows drive, where 9P filesystem
overhead makes builds ~4–70× slower (measured: `docs/build-log/001-bootstrap.md`), so the
daily loop is `tools/wsl-build.sh [test|bench]` — it mirrors the tree to WSL-native ext4 and
builds there (`docs/decisions.md`, ADR-001).

## Data

Market data is not committed. Phase 1 uses the free LOBSTER sample (AMZN 2012-06-21,
level 10) from lobsterdata.com and, availability permitting, a raw TotalView-ITCH 5.0 sample
day from emi.nasdaq.com. See `docs/decisions.md` (ADR-003).
