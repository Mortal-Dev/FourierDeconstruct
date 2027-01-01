#pragma once

#include <qendian.h>
#include <QFile>
#include <cstdint>
#include <vector>

#include "dsp/Session.h"

namespace fourier::io
{
    struct ProjectState
    {
        uint64_t first = 0;
        uint64_t count = 0;
        uint32_t waveCount = 0;
        bool keepRemainder = true;
        std::vector<dsp::EditableWave> waves;
    };

    class ProjectData
    {
    public:
        explicit ProjectData(QFile& file);
        explicit ProjectData(const std::vector<double>& originalSamples, const std::vector<double>& editedSamples,
            uint32_t sampleRate);

        ProjectState projectState;

        std::vector<uint8_t> serialize();
        [[nodiscard]] const std::vector<double>& getOriginalSamples() const;
        [[nodiscard]] const std::vector<double>& getEditedSamples() const;
        [[nodiscard]] uint32_t getSampleRate() const;

    private:
        template <typename T>
        void appendBigEndian(std::vector<std::uint8_t>& out, T value)
        {
            const auto offset = out.size();
            out.resize(offset + sizeof(T));
            qToBigEndian<T>(value, out.data() + offset);
        }

        static constexpr std::size_t headerOffset = 20;

        std::vector<double> m_originalSamples;
        std::vector<double> m_editedSamples;
        uint32_t m_sampleRate;
    };
}

