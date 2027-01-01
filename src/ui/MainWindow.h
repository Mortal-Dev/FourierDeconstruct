#pragma once

#include <QListWidget>
#include <QMainWindow>
#include <QSlider>
#include <QTimer>
#include <functional>
#include <vector>

#include "../audio/AudioPlayer.h"
#include "../dsp/Session.h"
#include "widgets/SpectrumWidget.h"
#include "widgets/WaveEditorWidget.h"
#include "widgets/WaveformWidget.h"

namespace fourier::ui
{
    class MainWindow : public QMainWindow
    {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);

    private:
        void createMenuBar();
        void createLayout();
        void importFile();
        void openFile();
        void saveFileAs();
        void exportFile();

        void loadRegion(std::size_t first, std::size_t count);
        void selectWave(int index);
        void applyToWaves(const std::function<void(dsp::EditableWave&)>& change);
        void wavesChanged();
        void updateListItem(int index);
        void renderResult();
        void play(const std::vector<double>& samples);

        dsp::Session m_session;
        std::vector<double> m_samples;
        std::vector<double> m_result;
        uint32_t m_sampleRate = 0;
        int m_selected = -1;
        size_t m_regionFirst = 0;

        audio::AudioPlayer* m_player;
        QTimer* m_renderTimer;
        widgets::WaveformWidget* m_waveformWidget{};
        widgets::WaveformWidget* m_resultWidget{};
        widgets::SpectrumWidget* m_spectrumWidget{};
        widgets::WaveEditorWidget* m_editorWidget{};
        QListWidget* m_waveList{};
        QSlider* m_countSlider{};
        QLabel* m_countLabel{};
        QCheckBox* m_remainderBox{};
        QCheckBox* m_differenceBox{};
    };
}
