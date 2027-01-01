#include "SpectrumWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

namespace fourier::ui::widgets
{
    SpectrumWidget::SpectrumWidget(QWidget* parent) : QWidget(parent)
    {
        setMinimumSize(300, 180);
    }

    void SpectrumWidget::setWaves(const std::vector<dsp::EditableWave>* waves)
    {
        // The axes are fixed here so they don't move while a wave is dragged
        m_waves = waves;
        m_maxFrequency = 100.0;
        m_maxAmplitude = 0.001;
        for (const auto& wave : *m_waves)
        {
            m_maxFrequency = std::max(m_maxFrequency, wave.original.frequency * 1.2);
            m_maxAmplitude = std::max(m_maxAmplitude, wave.original.amplitude * 1.5);
        }
        update();
    }

    void SpectrumWidget::setSelected(const int index)
    {
        m_selected = index;
        update();
    }

    // Square root height keeps quiet waves visible
    QPointF SpectrumWidget::toPoint(const dsp::Wave& wave) const
    {
        const double x = wave.frequency / m_maxFrequency * (width() - 1);
        const double level = std::sqrt(std::min(1.0, wave.amplitude / m_maxAmplitude));
        return {x, (height() - 20) * (1.0 - level) + 4};
    }

    void SpectrumWidget::paintEvent(QPaintEvent*)
    {
        QPainter painter(this);
        painter.fillRect(rect(), Qt::white);
        painter.setPen(Qt::darkGray);
        painter.drawText(rect(), Qt::AlignBottom | Qt::AlignLeft, "0 Hz");
        painter.drawText(rect(), Qt::AlignBottom | Qt::AlignRight,
                         QString::number(m_maxFrequency, 'f', 0) + " Hz");
        if (!m_waves)
            return;

        for (int i = 0; i < static_cast<int>(m_waves->size()); ++i)
        {
            const auto& wave = (*m_waves)[i];
            const QColor color = i == m_selected ? QColor(0xe0533d)
                                 : wave.muted ? QColor(0xc4c4c4) : QColor(0x3a7afe);
            const QPointF top = toPoint(wave.edited);
            painter.setPen(QPen(color, 2));
            painter.setBrush(color);
            painter.drawLine(QPointF(top.x(), height() - 16), top);
            painter.drawEllipse(top, 3, 3);
        }
    }

    void SpectrumWidget::mousePressEvent(QMouseEvent* event)
    {
        if (!m_waves || event->button() != Qt::LeftButton)
            return;

        m_pressed = event->position();
        int nearest = -1;
        double best = 12.0; // Pixels
        for (int i = 0; i < static_cast<int>(m_waves->size()); ++i)
        {
            const QPointF top = toPoint((*m_waves)[i].edited);
            const double distance = std::abs(top.x() - m_pressed.x()) + std::abs(top.y() - m_pressed.y()) * 0.05;
            if (distance < best)
            {
                best = distance;
                nearest = i;
            }
        }
        m_selected = nearest;
        emit waveSelected(nearest);
        update();
    }

    void SpectrumWidget::mouseMoveEvent(QMouseEvent* event)
    {
        const QPointF position = event->position();
        if (m_selected < 0 || !(event->buttons() & Qt::LeftButton)
            || (position - m_pressed).manhattanLength() < 5)
            return;

        const double frequency = std::clamp(position.x() / (width() - 1), 0.0, 1.0) * m_maxFrequency;
        const double level = std::clamp(1.0 - (position.y() - 4) / (height() - 20), 0.0, 1.0);
        emit waveDragged(frequency, level * level * m_maxAmplitude);
    }
}