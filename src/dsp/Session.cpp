#include "Session.h"

#include <algorithm>
#include <complex>
#include <numbers>
#include <utility>

namespace fourier::dsp
{
    void Session::analyze(std::vector<double> samples, const uint32_t sampleRate)
    {
        m_original = std::move(samples);
        m_sampleRate = sampleRate;
        m_waves.clear();

        auto waves = Decomposer::decompose(m_original, sampleRate);
        if (!waves.empty())
            waves.erase(waves.begin()); // The DC offset stays in the remainder

        const std::size_t count = std::min(kMaxWaves, waves.size());
        std::ranges::partial_sort(waves, waves.begin() + static_cast<std::ptrdiff_t>(count),
                                  [](const Wave& a, const Wave& b) { return a.amplitude > b.amplitude; });

        m_remainder = m_original;
        for (std::size_t i = 0; i < count; ++i)
        {
            m_waves.push_back({.original = waves[i], .edited = waves[i]});
            addWave(m_remainder, waves[i], -1.0);
        }
    }

    std::vector<double> Session::render(const std::size_t waveCount, const bool keepRemainder) const
    {
        const bool anySolo = std::ranges::any_of(m_waves, &EditableWave::solo);
        std::vector<double> output = keepRemainder && !anySolo
            ? m_remainder
            : std::vector(m_original.size(), 0.0);

        for (std::size_t i = 0; i < std::min(waveCount, m_waves.size()); ++i)
        {
            if (const EditableWave& wave = m_waves[i]; !wave.muted && (!anySolo || wave.solo))
                addWave(output, wave.edited, 1.0);
        }
        return output;
    }

    std::vector<double> Session::renderFull(const std::vector<double>& samples, const std::size_t regionFirst,
        const std::size_t waveCount, const bool keepRemainder) const
    {
        const std::size_t length = m_original.size();
        if (length == 0 || regionFirst + length > samples.size())
            return {};

        const bool anySolo = std::ranges::any_of(m_waves, &EditableWave::solo);
        const bool keep = keepRemainder && !anySolo;
        std::vector<double> output = keep ? samples : std::vector(samples.size(), 0.0);

        // Blocks are the size of the analyzed region and lined up with it
        std::size_t begin = 0;
        std::size_t end = regionFirst % length != 0 ? regionFirst % length : length;
        while (begin < samples.size())
        {
            end = std::min(end, samples.size());
            const std::size_t window = std::min(begin, samples.size() - length);
            const auto offset = static_cast<double>(begin - window);
            std::vector block(end - begin, 0.0);

            for (std::size_t i = 0; i < m_waves.size(); ++i)
            {
                const auto& [original, edited, muted, solo] = m_waves[i];
                const double omega = 2.0 * std::numbers::pi * original.frequency / m_sampleRate;
                const double newOmega = 2.0 * std::numbers::pi * edited.frequency / m_sampleRate;

                // Measure this wave in this part of the file
                std::complex<double> sum, rotation = 1.0;
                const auto step = std::polar(1.0, -omega);
                for (std::size_t k = 0; k < length; ++k)
                {
                    sum += samples[window + k] * rotation;
                    rotation *= step;
                }
                const bool nyquist = std::abs(original.frequency - m_sampleRate / 2.0) < 1e-6;
                sum *= (nyquist ? 1.0 : 2.0) / static_cast<double>(length);

                if (keep)
                    addWave(block, {.frequency = original.frequency, .amplitude = std::abs(sum),
                        .phase = std::arg(sum) + omega * offset}, -1.0);

                if (i >= waveCount || muted || (anySolo && !solo) || original.amplitude < 1e-9)
                    continue;

                // Keeps shifted waves continuous from one block to the next
                const double drift = (newOmega - omega) * (static_cast<double>(window) - static_cast<double>(regionFirst));
                addWave(block, {.frequency = edited.frequency,
                    .amplitude = std::abs(sum) * edited.amplitude / original.amplitude,
                    .phase = std::arg(sum) + edited.phase - original.phase + newOmega * offset + drift}, 1.0);
            }

            for (std::size_t n = 0; n < block.size(); ++n)
                output[begin + n] += block[n];
            begin = end;
            end += length;
        }
        return output;
    }

    void Session::addWave(std::vector<double>& output, const Wave& wave, const double sign) const
    {
        // Rotating a complex number is much faster than calling cos() for every sample
        std::complex<double> value = std::polar(wave.amplitude * sign, wave.phase);
        const auto step = std::polar(1.0, 2.0 * std::numbers::pi * wave.frequency / m_sampleRate);

        for (double& sample : output)
        {
            sample += value.real();
            value *= step;
        }
    }
}
