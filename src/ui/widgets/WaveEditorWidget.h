//
// Created by charl on 12/31/2026.
//

#pragma once

#include <QCheckBox>
#include <QLabel>
#include <QSlider>
#include <QWidget>

#include "../../dsp/Session.h"

namespace fourier::ui::widgets
{
    class WaveEditorWidget : public QWidget
    {
        Q_OBJECT
   public:
        explicit WaveEditorWidget(QWidget* parent = nullptr);
        void setWave(const dsp::EditableWave* wave, int maxFrequency);

        signals:
            void waveChanged(const dsp::EditableWave& wave);

    private:
        void updateLabels() const;

        dsp::EditableWave m_wave{};
        QSlider* m_frequency;
        QSlider* m_amplitude;
        QSlider* m_phase;
        QLabel* m_frequencyLabel{};
        QLabel* m_amplitudeLabel{};
        QLabel* m_phaseLabel{};
        QCheckBox* m_mute;
        QCheckBox* m_solo;

    };
}

