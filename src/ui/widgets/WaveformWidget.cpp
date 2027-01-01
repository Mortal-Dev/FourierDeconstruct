#include "WaveformWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <utility>

namespace fourier::ui::widgets
{
    WaveformWidget::WaveformWidget(QWidget* parent) : QWidget(parent)
    {
        setMinimumHeight(120);
    }

    void WaveformWidget::setSamples(std::vector<double> samples, const uint32_t sampleRate)
    {
        m_samples = std::move(samples);
        m_sampleRate = sampleRate;
        update();
    }

    void WaveformWidget::setComparison(std::vector<double> reference, std::vector<double> difference)
    {
        m_reference = std::move(reference);
        m_difference = std::move(difference);
        update();
    }

    void WaveformWidget::setSelection(const std::size_t first, const std::size_t count)
    {
        m_first = first;
        m_count = count;
        update();
    }

    void WaveformWidget::paintEvent(QPaintEvent*)
    {
        QPainter painter(this);
        painter.fillRect(rect(), Qt::white);

        if (m_selectable && !m_samples.empty())
        {
            const double scale = static_cast<double>(width()) / static_cast<double>(m_samples.size());
            painter.fillRect(QRectF(static_cast<double>(m_first) * scale, 0,
                                    std::max(2.0, static_cast<double>(m_count) * scale), height()),
                             QColor(0xdbe7ff));
        }

        drawTrace(painter, m_reference, QColor(0xc4c4c4));
        drawTrace(painter, m_samples, QColor(0x3a7afe));
        drawTrace(painter, m_difference, QColor(0xe0533d));
    }

    void WaveformWidget::drawTrace(QPainter& painter, const std::vector<double>& samples,
                                   const QColor& color) const
    {
        if (samples.empty())
            return;

        painter.setPen(color);
        const double mid = height() / 2.0;
        const std::size_t count = samples.size();
        const std::size_t columns = width();

        // One vertical line per pixel, from the lowest to highest sample there
        for (std::size_t x = 0; x < columns; ++x)
        {
            const std::size_t first = x * count / columns;
            const std::size_t next = (x + 1) * count / columns;
            const std::size_t last = std::min(count, std::max(next, first + 1) + 1);

            const auto [low, high] = std::minmax_element(
                samples.begin() + static_cast<std::ptrdiff_t>(first),
                samples.begin() + static_cast<std::ptrdiff_t>(last));

            painter.drawLine(QPointF(static_cast<qreal>(x), mid - *high * mid),
                             QPointF(static_cast<qreal>(x), mid - *low * mid));
        }
    }

    std::size_t WaveformWidget::sampleAt(const double x) const
    {
        const double position = std::clamp(x / std::max(1, width()), 0.0, 1.0);
        return static_cast<std::size_t>(position * static_cast<double>(m_samples.size()));
    }

    void WaveformWidget::mousePressEvent(QMouseEvent* event)
    {
        if (!m_selectable || m_samples.empty() || event->button() != Qt::LeftButton)
            return;

        m_dragging = true;
        m_anchor = sampleAt(event->position().x());
        setSelection(m_anchor, 0);
    }

    void WaveformWidget::mouseMoveEvent(QMouseEvent* event)
    {
        if (!m_dragging)
            return;

        const std::size_t current = sampleAt(event->position().x());
        setSelection(std::min(m_anchor, current), std::max(m_anchor, current) - std::min(m_anchor, current));
    }

    void WaveformWidget::mouseReleaseEvent(QMouseEvent*)
    {
        if (!m_dragging)
            return;

        m_dragging = false;
        emit selectionChanged(m_first, m_count);
    }
}