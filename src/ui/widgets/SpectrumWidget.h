//
// Created by charl on 12/31/2026.
//

#pragma once

#include <QWidget>
#include <vector>

#include "../../dsp/Session.h"

namespace fourier::ui::widgets
{
    class SpectrumWidget : public QWidget
    {
        Q_OBJECT
    public:
        explicit SpectrumWidget(QWidget* parent = nullptr);
        void setWaves(const std::vector<dsp::EditableWave>* waves);
        void setSelected(int index);

        signals:
            void waveSelected(int index);
        void waveDragged(double frequency, double amplitude);

    protected:
        void paintEvent(QPaintEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;

    private:
        [[nodiscard]] QPointF toPoint(const dsp::Wave& wave) const;

        const std::vector<dsp::EditableWave>* m_waves = nullptr;
        double m_maxFrequency = 1.0;
        double m_maxAmplitude = 1.0;
        int m_selected = -1;
        QPointF m_pressed;
    };
}
