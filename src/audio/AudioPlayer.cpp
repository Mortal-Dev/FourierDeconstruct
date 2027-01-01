//
// Created by charl on 12/31/2026.
//

#include "AudioPlayer.h"

#include <QAudioDevice>
#include <QMediaDevices>
#include <algorithm>

namespace fourier::audio
{
    AudioPlayer::~AudioPlayer()
    {
        stop();
    }

    bool AudioPlayer::play(const std::vector<double>& samples, const uint32_t sampleRate)
    {
        stop();
        if (samples.empty())
            return false;

        QAudioFormat format;
        format.setSampleRate(static_cast<int>(sampleRate));
        format.setChannelCount(1);
        format.setSampleFormat(QAudioFormat::Int16);

        const QAudioDevice device = QMediaDevices::defaultAudioOutput();
        if (device.isNull() || !device.isFormatSupported(format))
            return false;

        m_data.resize(static_cast<qsizetype>(samples.size() * sizeof(qint16)));
        auto* out = reinterpret_cast<qint16*>(m_data.data());
        for (const double sample : samples)
            *out++ = static_cast<qint16>(std::clamp(sample, -1.0, 1.0) * 32767.0);

        m_buffer.setBuffer(&m_data);
        m_buffer.open(QIODevice::ReadOnly);
        m_sink = std::make_unique<QAudioSink>(device, format);
        m_sink->start(&m_buffer);
        return true;
    }

    void AudioPlayer::stop()
    {
        m_sink.reset();
        m_buffer.close();
    }
}