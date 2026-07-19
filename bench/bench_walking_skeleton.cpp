#include <benchmark/benchmark.h>

#include "matcha/version.hpp"

// Walking-skeleton benchmark: proves Google Benchmark builds and runs.
// DoNotOptimize keeps the compiler from folding the constexpr call away.
static void BM_fibonacci(benchmark::State& state) {
    const auto n = static_cast<std::uint64_t>(state.range(0));
    for (auto _ : state) {
        benchmark::DoNotOptimize(matcha::fibonacci(n));
    }
}
BENCHMARK(BM_fibonacci)->Arg(10)->Arg(64);
