#include <cstdio>

#include "matcha/version.hpp"

int main() {
    std::printf("matcha %s — walking skeleton (fib(10) = %llu)\n",
                matcha::kVersion.data(),
                static_cast<unsigned long long>(matcha::fibonacci(10)));
    return 0;
}
