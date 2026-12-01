// Deterministic PRNG for textures and the airbrush. No rand(), no
// std::*_distribution: those differ between the C library and MSVC.
#pragma once

#include <cstdint>

namespace lp {

class Pcg32 {
public:
    Pcg32() { seed(0x853c49e6748fea9bULL, 0xda3e39cb94b95bdbULL); }
    explicit Pcg32(std::uint64_t s) { seed(s, 0xda3e39cb94b95bdbULL); }
    Pcg32(std::uint64_t s, std::uint64_t stream) { seed(s, stream); }

    void seed(std::uint64_t s, std::uint64_t stream)
    {
        m_state = 0;
        m_inc = (stream << 1u) | 1u;
        next();
        m_state += s;
        next();
    }

    std::uint32_t next()
    {
        const std::uint64_t old = m_state;
        m_state = old * 6364136223846793005ULL + m_inc;
        const std::uint32_t xorshifted = static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
        const std::uint32_t rot = static_cast<std::uint32_t>(old >> 59u);
        return (xorshifted >> rot) | (xorshifted << ((~rot + 1u) & 31u));
    }

    // Uniform in [0, 1), built from 32 bits with exact float arithmetic.
    double uniform()
    {
        return static_cast<double>(next() >> 8) * (1.0 / 16777216.0);
    }

    int range(int n)  // n > 0
    {
        if (n <= 1)
            return 0;
        // Rejection sampling over the full 32-bit span: exact, and the same
        // sequence on every platform.
        const std::uint64_t span = 1ull << 32;
        const std::uint32_t limit =
            static_cast<std::uint32_t>(span - span % static_cast<std::uint64_t>(n));
        std::uint32_t v;
        do {
            v = next();
        } while (v >= limit);
        return static_cast<int>(v % static_cast<std::uint32_t>(n));
    }

private:
    std::uint64_t m_state = 0;
    std::uint64_t m_inc = 1;
};

} // namespace lp
