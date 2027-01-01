//
// Created by charl on 12/31/2026.
//

#pragma once

#include <cstdint>
#include <vector>

#include "Decomposer.h"

namespace fourier::dsp
{
    struct EditableWave
    {
        Wave original{};
        Wave edited{};
        bool muted = false;
        bool solo = false;
    };

    // Holds the analyzed region and the edits. The original samples are never modified.
    class Session
    {
    public:
        static constexpr std::size_t kMaxWaves = 64;

        void analyze(std::vector<double> samples, uint32_t sampleRate);
        [[nodiscard]] std::vector<double> render(std::size_t waveCount, bool keepRemainder) const;
        [[nodiscard]] std::vector<double> renderFull(const std::vector<double>& samples,std::size_t regionFirst,
            std::size_t waveCount, bool keepRemainder) const;

        std::vector<EditableWave>& waves() { return m_waves; }
        [[nodiscard]] const std::vector<double>& original() const { return m_original; }
        [[nodiscard]] uint32_t sampleRate() const { return m_sampleRate; }

    private:
        void addWave(std::vector<double>& output, const Wave& wave, double sign) const;

        std::vector<double> m_original;
        std::vector<double> m_remainder;
        std::vector<EditableWave> m_waves;
        uint32_t m_sampleRate = 0;
    };
}
