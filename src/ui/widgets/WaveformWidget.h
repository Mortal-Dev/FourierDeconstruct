#pragma once

#include <QWidget>
#include <cstdint>
#include <vector>

namespace fourier::ui::widgets
{
    class WaveformWidget : public QWidget
    {
        Q_OBJECT
    public:
        explicit WaveformWidget(QWidget* parent = nullptr);
        void setSamples(std::vector<double> samples, uint32_t sampleRate);
        void setComparison(std::vector<double> reference, std::vector<double> difference);
        void setSelection(std::size_t first, std::size_t count);
        void setSelectable(const bool selectable) { m_selectable = selectable; }

        signals:
            void selectionChanged(std::size_t first, std::size_t count);

    protected:
        void paintEvent(QPaintEvent* event) override;
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;

    private:
        void drawTrace(QPainter& painter, const std::vector<double>& samples, const QColor& color) const;
        [[nodiscard]] std::size_t sampleAt(double x) const;

        std::vector<double> m_samples;
        std::vector<double> m_reference;
        std::vector<double> m_difference;
        uint32_t m_sampleRate = 0;
        std::size_t m_first = 0;
        std::size_t m_count = 0;
        std::size_t m_anchor = 0;
        bool m_selectable = false;
        bool m_dragging = false;
    };
}
