#include <catch2/catch_test_macros.hpp>

#include "matcha/version.hpp"

TEST_CASE("walking skeleton: toolchain, headers and test runner all work") {
    STATIC_REQUIRE(matcha::fibonacci(0) == 0);   // constexpr → evaluated at compile time
    REQUIRE(matcha::fibonacci(1) == 1);
    REQUIRE(matcha::fibonacci(10) == 55);
    REQUIRE(matcha::kVersion == "0.0.1");
}
