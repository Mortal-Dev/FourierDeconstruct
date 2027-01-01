#pragma once

#include <vector>
#include <cstdint>

namespace fourier::dsp
{
    struct Wave
    {
        double frequency;
        double amplitude;
        double phase;
    };

    class Decomposer
    {
    public:
        static std::vector<Wave> decompose(const std::vector<double>& samples, uint32_t sampleRate);
    };
}

