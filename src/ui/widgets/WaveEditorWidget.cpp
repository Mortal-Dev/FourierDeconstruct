//
// Created by charl on 12/31/2026.
//

#include "WaveEditorWidget.h"

#include <QSignalBlocker>
#include <QVBoxLayout>
#include <cmath>
#include <numbers>

namespace fourier::ui::widgets
{
    namespace
    {
        constexpr double kAmplitudeSteps = 10000.0;
        constexpr double kDegrees = 180.0 / std::numbers::pi;
    }

    WaveEditorWidget::WaveEditorWidget(QWidget* parent) : QWidget(parent)
    {
        auto* layout = new QVBoxLayout(this);
        const auto addSlider = [this, layout](QLabel*& label, const int minimum, const int maximum)
        {
            label = new QLabel(this);
            auto* slider = new QSlider(Qt::Horizontal, this);
            slider->setRange(minimum, maximum);
            layout->addWidget(label);
            layout->addWidget(slider);
            return slider;
        };

        m_frequency = addSlider(m_frequencyLabel, 0, 22050);
        m_amplitude = addSlider(m_amplitudeLabel, 0, static_cast<int>(kAmplitudeSteps));
        m_phase = addSlider(m_phaseLabel, -180, 180);
        m_mute = new QCheckBox("Mute", this);
        m_solo = new QCheckBox("Solo", this);
        layout->addWidget(m_mute);
        layout->addWidget(m_solo);
        layout->addStretch();

        connect(m_frequency, &QSlider::valueChanged, this, [this](const int value)
        {
            m_wave.edited.frequency = value;
            updateLabels();
            emit waveChanged(m_wave);
        });
        connect(m_amplitude, &QSlider::valueChanged, this, [this](const int value)
        {
            m_wave.edited.amplitude = value / kAmplitudeSteps;
            updateLabels();
            emit waveChanged(m_wave);
        });
        connect(m_phase, &QSlider::valueChanged, this, [this](const int value)
        {
            m_wave.edited.phase = value / kDegrees;
            updateLabels();
            emit waveChanged(m_wave);
        });
        connect(m_mute, &QCheckBox::toggled, this, [this](const bool checked)
        {
            m_wave.muted = checked;
            emit waveChanged(m_wave);
        });
        connect(m_solo, &QCheckBox::toggled, this, [this](const bool checked)
        {
            m_wave.solo = checked;
            emit waveChanged(m_wave);
        });

        setWave(nullptr, 22050);
    }

    void WaveEditorWidget::setWave(const dsp::EditableWave* wave, const int maxFrequency)
    {
        const QSignalBlocker blockers[] = {QSignalBlocker(m_frequency), QSignalBlocker(m_amplitude),
            QSignalBlocker(m_phase), QSignalBlocker(m_mute), QSignalBlocker(m_solo)};

        setEnabled(wave != nullptr);
        m_wave = wave ? *wave : dsp::EditableWave{};
        m_frequency->setMaximum(maxFrequency);
        m_frequency->setValue(static_cast<int>(std::lround(m_wave.edited.frequency)));
        m_amplitude->setValue(static_cast<int>(std::lround(m_wave.edited.amplitude * kAmplitudeSteps)));
        m_phase->setValue(static_cast<int>(std::lround(m_wave.edited.phase * kDegrees)));
        m_mute->setChecked(m_wave.muted);
        m_solo->setChecked(m_wave.solo);
        updateLabels();
    }

    void WaveEditorWidget::updateLabels() const
    {
        m_frequencyLabel->setText(QString("Frequency: %1 Hz").arg(m_wave.edited.frequency, 0, 'f', 1));
        m_amplitudeLabel->setText(QString("Amplitude: %1").arg(m_wave.edited.amplitude, 0, 'f', 4));
        m_phaseLabel->setText(QString("Phase: %1°").arg(m_wave.edited.phase * kDegrees, 0, 'f', 0));
    }
}
