#pragma once

#include <cstdint>
#include <cmath>

class Welford {
private:
    uint32_t m_n = 0;
    double m_mean = 0.0;
    double m_M2 = 0.0;

public:
    constexpr Welford() noexcept : m_n(0), m_mean(0), m_M2(0) {}

    void addDataPoint(uint16_t x) {
        m_n++;
        double delta = x - m_mean;
        double delta_n = delta / m_n;
        m_mean += delta_n;
        m_M2 += delta * (x - m_mean); // Notice: x - m_mean instead of delta_n
    }

    constexpr uint32_t getN() const noexcept { return m_n; }
    constexpr double mean() const noexcept { return m_mean; }
    double variance() const noexcept { return m_n > 1 ? m_M2 / (m_n - 1) : 0.0; }
    double stddev() const noexcept { return std::sqrt(variance()); }
    uint16_t threshold() const noexcept { 
        return static_cast<uint16_t>(std::ceil(m_mean + 10 * std::sqrt(m_n > 0 ? m_M2 / m_n : 0.0))); 
    }
};

