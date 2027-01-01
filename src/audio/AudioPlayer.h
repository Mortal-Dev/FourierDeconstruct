//
// Created by charl on 12/31/2026.
//

#pragma once

#include <qobject.h>
#include <QAudioSink>
#include <QBuffer>

namespace fourier::audio
{
    class AudioPlayer : public QObject
    {
        Q_OBJECT
    public:
        using QObject::QObject;
        ~AudioPlayer() override;

        bool play(const std::vector<double>& samples, uint32_t sampleRate);
        void stop();

    private:
        QByteArray m_data;
        QBuffer m_buffer;
        std::unique_ptr<QAudioSink> m_sink;
    };
}

