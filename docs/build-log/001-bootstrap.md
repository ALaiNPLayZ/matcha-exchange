# 001 — Phase 0 bootstrap: toolchain, walking skeleton, data

**Date:** 2026-07-19

## What was built

- WSL2 **Ubuntu 24.04** distro installed and configured non-interactively (user `harsh`,
  passwordless sudo, default user via `/etc/wsl.conf`); toolchain: gcc 13.3.0, CMake 3.28.3,
  Ninja 1.11.1, git 2.43.0, linux-tools (perf), unzip, curl.
- **Walking skeleton**: top-level CMake project (C++20, `-Wall -Wextra -Werror`, Ninja) with
  three targets — `matcha` (hello binary), `matcha_tests` (1 Catch2 test via
  `catch_discover_tests`), `matcha_bench` (1 Google Benchmark) — over a shared
  `matcha_core` interface library. Catch2 v3.7.1 + benchmark v1.9.1 via FetchContent,
  pinned tags (ADR-002).
- **Data**: LOBSTER AMZN 2012-06-21 level-10 message+orderbook CSVs (oracle for Phase 1),
  hash-verified; Nasdaq `12302019.NASDAQ_ITCH50.gz` full-day ITCH 5.0 capture downloaded
  from emi.nasdaq.com — 3 524 013 057 bytes, `gzip -t` integrity check passed.
- **Docs**: concept notes `limit-order-book` and `itch-and-lobster-data`; seeded
  `concepts/INDEX.md`, `features/INDEX.md`, `decisions.md` (ADR-001..003); README;
  `.clang-format`.

## Why now

Phase 0 exists to remove every "does my machine even work?" unknown before Phase 1 touches
real logic: prove compiler + test runner + benchmark runner end to end, get the data into
hand, and set up the documentation system the whole project depends on.

## How it works

One CMake project; `tests/` and `bench/` are subdirectories linking against `matcha_core`
(header-only for now, holding a `constexpr fibonacci` placeholder). The skeleton's only job
is to prove the pipeline: compile with warnings-as-errors, discover and run a Catch2 test
through CTest, and execute a Google Benchmark — all inside WSL2 against sources living on
the Windows drive via `/mnt/d`.

## How it was tested

```
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # in WSL, from /mnt/d project dir
cmake --build build          # 136/136 targets OK, zero warnings
./build/matcha               # "matcha 0.0.1 — walking skeleton (fib(10) = 55)"
ctest --test-dir build       # 1/1 tests passed
./build/bench/matcha_bench   # both benchmark cases ran
```

Data integrity: SHA-256 of both LOBSTER CSVs matches the mirror's Git-LFS OIDs (values in
ADR-003). ITCH file spot-check: first decompressed bytes hand-parse as a valid length-prefixed
`S` System Event (timestamp ≈ 03:04:40 ET) followed by an `R` Stock Directory entry for
ticker "A" — consistent with the ITCH 5.0 spec's expected start-of-day sequence.

## Numbers measured

Build-system numbers only — no performance claims from a walking skeleton
(`BM_fibonacci/10 ≈ 6 ns` proves the harness runs, nothing more).

| Measurement (Release, cold FetchContent) | /mnt/d (9P) | WSL ext4 | speedup |
|------------------------------------------|-------------|----------|---------|
| clean configure + build                  | 2 m 23.7 s  | 1 m 17.6 s | 1.9× |
| incremental build (touch 1 header)       | 10.0 s      | 2.7 s    | 3.7× |
| no-op build ("no work to do")            | 2.8 s       | 0.042 s  | 67× |

The day-to-day loop (no-op checks, incrementals, ctest) is what matters — ext4 wins it
outright, so ADR-001's fallback was adopted the same day (see below). `tools/wsl-build.sh`
makes the mirror workflow one command: rsync → configure → build → optional test/bench.

## Decisions made

- ADR-001: WSL2 build host; `/mnt/d` builds hit the pre-agreed 60 s trigger on day one, the
  ext4 mirror was measured and adopted the same day (`tools/wsl-build.sh`).
- ADR-002: Catch2 + Google Benchmark via FetchContent, pinned tags.
- ADR-003: data situation was the reverse of SPEC's expectation (ITCH available, LOBSTER free
  samples discontinued) — real ITCH from Nasdaq + hash-verified mirror for the LOBSTER oracle.

## Files touched

`CMakeLists.txt`, `include/matcha/version.hpp`, `src/main.cpp`, `tests/`, `bench/`,
`README.md`, `.clang-format`, `docs/concepts/{INDEX,limit-order-book,itch-and-lobster-data}.md`,
`docs/features/INDEX.md`, `docs/decisions.md`, `PROGRESS.md`.

## Concepts involved

- [limit-order-book](../concepts/limit-order-book.md) — what we are going to rebuild.
- [itch-and-lobster-data](../concepts/itch-and-lobster-data.md) — what the downloaded bytes
  mean and why the LOBSTER pair is our oracle.
