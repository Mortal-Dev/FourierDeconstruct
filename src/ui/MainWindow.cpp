#include "MainWindow.h"

#include <AudioFile.h>
#include <QSaveFile>
#include <QFileDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <print>
#include <QApplication>
#include <qcoreapplication.h>

#include "io/ProjectData.h"

namespace fourier::ui
{
    namespace
    {
        constexpr std::size_t kMaxSeconds = 120;
    }

    MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
    {
        m_player = new audio::AudioPlayer(this);
        m_renderTimer = new QTimer(this);
        m_renderTimer->setSingleShot(true);
        connect(m_renderTimer, &QTimer::timeout, this, &MainWindow::renderResult);

        createLayout();
        createMenuBar();
        statusBar()->showMessage("File > Import a WAV file to begin.");
    }

    void MainWindow::createMenuBar()
    {
        QMenu* fileMenu = menuBar()->addMenu("&File");
        const QAction* importFileAction = fileMenu->addAction("Import WAV");
        connect(importFileAction, &QAction::triggered, this, &MainWindow::importFile);

        const QAction* exportAction = fileMenu->addAction("&Export WAV");
        connect(exportAction, &QAction::triggered, this, &MainWindow::exportFile);

        const QAction* openAction = fileMenu->addAction("&Open");
        connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

        const QAction* saveFileAsAction = fileMenu->addAction("&Save As");
        connect(saveFileAsAction, &QAction::triggered, this, &MainWindow::saveFileAs);
    }

    void MainWindow::createLayout()
    {
        auto* central = new QWidget(this);
        auto* layout = new QVBoxLayout(central);
        const auto addButton = [this, central](QBoxLayout* row, const QString& text,
                                               const std::function<void()>& action)
        {
            auto* button = new QPushButton(text, central);
            connect(button, &QPushButton::clicked, this, action);
            row->addWidget(button);
        };

        // Stage 1: original
        layout->addWidget(new QLabel("Original (drag to select sections of the signal)", central));
        m_waveformWidget = new widgets::WaveformWidget(central);
        m_waveformWidget->setSelectable(true);
        layout->addWidget(m_waveformWidget, 1);
        connect(m_waveformWidget, &widgets::WaveformWidget::selectionChanged, this, &MainWindow::loadRegion);

        // Stage 2: components
        auto* splitter = new QSplitter(central);
        m_waveList = new QListWidget(splitter);
        m_spectrumWidget = new widgets::SpectrumWidget(splitter);
        m_editorWidget = new widgets::WaveEditorWidget(splitter);
        splitter->setStretchFactor(1, 1);
        splitter->setSizes({220, 600, 240});
        layout->addWidget(splitter, 2);

        connect(m_waveList, &QListWidget::currentRowChanged, this, &MainWindow::selectWave);
        connect(m_spectrumWidget, &widgets::SpectrumWidget::waveSelected, this, &MainWindow::selectWave);
        connect(m_spectrumWidget, &widgets::SpectrumWidget::waveDragged, this,
                [this](const double frequency, const double amplitude)
        {
            if (m_selected < 0)
                return;
            auto& wave = m_session.waves()[m_selected];
            wave.edited.frequency = frequency;
            wave.edited.amplitude = amplitude;
            m_editorWidget->setWave(&wave, static_cast<int>(m_sampleRate / 2));
            wavesChanged();
        });
        connect(m_editorWidget, &widgets::WaveEditorWidget::waveChanged, this,
                [this](const dsp::EditableWave& wave)
        {
            if (m_selected < 0)
                return;
            m_session.waves()[m_selected] = wave;
            wavesChanged();
        });

        // Bulk tools
        auto* tools = new QHBoxLayout;
        layout->addLayout(tools);
        addButton(tools, "Low-pass at selected", [this]
        {
            if (m_selected < 0)
                return;
            const double cutoff = m_session.waves()[m_selected].edited.frequency;
            applyToWaves([cutoff](dsp::EditableWave& w) { w.muted |= w.edited.frequency > cutoff; });
        });
        addButton(tools, "High-pass at selected", [this]
        {
            if (m_selected < 0)
                return;
            const double cutoff = m_session.waves()[m_selected].edited.frequency;
            applyToWaves([cutoff](dsp::EditableWave& w) { w.muted |= w.edited.frequency < cutoff; });
        });
        addButton(tools, "Mute quiet", [this]
        {
            double loudest = 0.0;
            for (const auto& wave : m_session.waves())
                loudest = std::max(loudest, wave.edited.amplitude);
            applyToWaves([loudest](dsp::EditableWave& w) { w.muted |= w.edited.amplitude < loudest * 0.1; });
        });
        const auto shift = [this](const double semitones)
        {
            const double ratio = std::pow(2.0, semitones / 12.0);
            const double nyquist = m_sampleRate / 2.0;
            applyToWaves([ratio, nyquist](dsp::EditableWave& w)
            {
                w.edited.frequency = std::min(nyquist, w.edited.frequency * ratio);
            });
        };
        addButton(tools, "Pitch -1", [shift] { shift(-1.0); });
        addButton(tools, "Pitch +1", [shift] { shift(1.0); });
        addButton(tools, "Reset all", [this]
        {
            applyToWaves([](dsp::EditableWave& w) { w = {.original = w.original, .edited = w.original}; });
        });

        // Stage 3: result
        auto* options = new QHBoxLayout;
        layout->addLayout(options);
        m_countLabel = new QLabel("Waves: 0", central);
        m_countSlider = new QSlider(Qt::Horizontal, central);
        m_countSlider->setRange(0, 0);
        m_remainderBox = new QCheckBox("Keep remaining detail", central);
        m_remainderBox->setChecked(true);
        m_differenceBox = new QCheckBox("Show difference (red)", central);
        options->addWidget(m_countLabel);
        options->addWidget(m_countSlider, 1);
        options->addWidget(m_remainderBox);
        options->addWidget(m_differenceBox);
        connect(m_countSlider, &QSlider::valueChanged, this, &MainWindow::wavesChanged);
        connect(m_remainderBox, &QCheckBox::toggled, this, &MainWindow::wavesChanged);
        connect(m_differenceBox, &QCheckBox::toggled, this, &MainWindow::wavesChanged);

        layout->addWidget(new QLabel("Reconstructed (original in grey)", central));
        m_resultWidget = new widgets::WaveformWidget(central);
        layout->addWidget(m_resultWidget, 1);

        auto* playback = new QHBoxLayout;
        layout->addLayout(playback);
        addButton(playback, "Play original", [this] { play(m_session.original()); });
        addButton(playback, "Play new", [this]
        {
            if (m_renderTimer->isActive())
                renderResult();
            play(m_result);
        });
        addButton(playback, "Stop", [this] { m_player->stop(); });
        playback->addStretch();

        setCentralWidget(central);
    }

    void MainWindow::importFile()
    {
        const QString path = QFileDialog::getOpenFileName(this, "Import", "",
            tr("WAV files (*.wav);;All Files (*)"));
        if (path.isEmpty())
            return;

        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
        {
            QMessageBox::warning(this, "Open", "Could not open the file.");
            return;
        }

        const QByteArray bytes = file.readAll();
        const std::vector<std::uint8_t> data(bytes.begin(), bytes.end());

        AudioFile<double> audio;
        if (!audio.loadFromMemory(data) || audio.samples.empty() || audio.samples[0].empty())
        {
            QMessageBox::warning(this, "Open", "Could not load the audio file.");
            return;
        }

        m_sampleRate = audio.getSampleRate();
        m_samples = audio.samples[0];
        m_waveformWidget->setSamples(m_samples, m_sampleRate);

        const std::size_t count = std::min<std::size_t>(m_samples.size(), m_sampleRate);
        m_waveformWidget->setSelection(0, count);
        loadRegion(0, count);
    }

    void MainWindow::loadRegion(const std::size_t first, std::size_t count)
    {
        count = std::min({count, m_samples.size() - std::min(first, m_samples.size()),
                          static_cast<std::size_t>(m_sampleRate) * kMaxSeconds});
        if (count < 16)
            return;

        m_regionFirst = first;
        m_player->stop();
        m_waveformWidget->setSelection(first, count);
        const auto begin = m_samples.begin() + static_cast<std::ptrdiff_t>(first);
        m_session.analyze({begin, begin + static_cast<std::ptrdiff_t>(count)}, m_sampleRate);

        const int waveCount = static_cast<int>(m_session.waves().size());
        {
            const QSignalBlocker listBlocker(m_waveList);
            const QSignalBlocker sliderBlocker(m_countSlider);
            m_waveList->clear();
            for (int i = 0; i < waveCount; ++i)
            {
                m_waveList->addItem(QString());
                updateListItem(i);
            }
            m_countSlider->setRange(0, waveCount);
            m_countSlider->setValue(waveCount);
        }
        m_spectrumWidget->setWaves(&m_session.waves());
        selectWave(waveCount > 0 ? 0 : -1);
        renderResult();
        statusBar()->showMessage(QString("Analyzed %1 seconds.")
            .arg(static_cast<double>(count) / m_sampleRate, 0, 'f', 2));
    }

    void MainWindow::selectWave(const int index)
    {
        m_selected = index;
        const QSignalBlocker blocker(m_waveList);
        m_waveList->setCurrentRow(index);
        m_spectrumWidget->setSelected(index);
        m_editorWidget->setWave(index < 0 ? nullptr : &m_session.waves()[index],
                                static_cast<int>(m_sampleRate / 2));
    }

    void MainWindow::applyToWaves(const std::function<void(dsp::EditableWave&)>& change)
    {
        std::ranges::for_each(m_session.waves(), change);
        for (int i = 0; i < m_waveList->count(); ++i)
            updateListItem(i);
        selectWave(m_selected);
        wavesChanged();
    }

    void MainWindow::wavesChanged()
    {
        if (m_selected >= 0)
            updateListItem(m_selected);
        m_spectrumWidget->update();
        m_renderTimer->start(50); // Avoids rebuilding the signal on every mouse movement
    }

    void MainWindow::updateListItem(const int index)
    {
        const auto& wave = m_session.waves()[index];
        m_waveList->item(index)->setText(QString("%1. %2 Hz  %3%4%5")
            .arg(index + 1)
            .arg(wave.edited.frequency, 0, 'f', 1)
            .arg(wave.edited.amplitude, 0, 'f', 3)
            .arg(wave.muted ? " [M]" : "", wave.solo ? " [S]" : ""));
    }

    void MainWindow::renderResult()
    {
        m_renderTimer->stop();
        const auto count = static_cast<std::size_t>(m_countSlider->value());
        m_countLabel->setText(QString("Waves: %1").arg(count));
        m_result = m_session.render(count, m_remainderBox->isChecked());

        std::vector<double> difference;
        if (m_differenceBox->isChecked())
        {
            difference = m_result;
            for (std::size_t i = 0; i < difference.size(); ++i)
                difference[i] -= m_session.original()[i];
        }
        m_resultWidget->setSamples(m_result, m_sampleRate);
        m_resultWidget->setComparison(m_session.original(), std::move(difference));
    }

    void MainWindow::play(const std::vector<double>& samples)
    {
        if (!samples.empty() && !m_player->play(samples, m_sampleRate))
            QMessageBox::warning(this, "Playback", "The audio device can't play this format.");
    }

    void MainWindow::openFile()
    {
        const QString path = QFileDialog::getOpenFileName(this, "Open", "",
            tr("FD files (*.fd);;All Files (*)"));
        if (path.isEmpty())
            return;

        QFile file(path);

        try
        {
            const io::ProjectData projectData(file);
            m_sampleRate = projectData.getSampleRate();
            m_samples = projectData.getOriginalSamples();
            m_waveformWidget->setSamples(m_samples, m_sampleRate);

            const auto& state = projectData.projectState;
            loadRegion(state.first, state.count);

            auto& waves = m_session.waves();
            for (std::size_t i = 0; i < std::min(waves.size(), state.waves.size()); ++i)
            {
                waves[i].edited = state.waves[i].edited;
                waves[i].muted = state.waves[i].muted;
                waves[i].solo = state.waves[i].solo;
                updateListItem(static_cast<int>(i));
            }

            const QSignalBlocker sliderBlocker(m_countSlider);
            const QSignalBlocker boxBlocker(m_remainderBox);
            m_countSlider->setValue(static_cast<int>(state.waveCount));
            m_remainderBox->setChecked(state.keepRemainder);
            selectWave(m_selected);
            m_spectrumWidget->update();
            renderResult();
        }
        catch (const std::exception& e)
        {
            QMessageBox::warning(this, "Open", e.what());
        }
    }

    void MainWindow::saveFileAs()
    {
        const std::vector<double> editedSamples = m_session.render(dsp::Session::kMaxWaves, true);
        io::ProjectData projectData(m_samples, editedSamples, m_sampleRate);
        projectData.projectState =
        {
            .first = m_regionFirst,
            .count = m_session.original().size(),
            .waveCount = static_cast<uint32_t>(m_countSlider->value()),
            .keepRemainder = m_remainderBox->isChecked(),
            .waves = m_session.waves()
        };
        const std::vector<uint8_t> serializedData = projectData.serialize();

        const QString filePath = QFileDialog::getSaveFileName(this, "Save File",
            QDir::homePath() + "/data.fd", "Fourier Deconstruct (*.fd);;All Files (*)");
        if (filePath.isEmpty())
            return;

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly))
        {
            QMessageBox::warning(this, "Export", "Unable to save file. " + file.errorString());
            return;
        }
        file.write(reinterpret_cast<const char*>(serializedData.data()), static_cast<qint64>(serializedData.size()));
        file.close();
    }

    void MainWindow::exportFile()
    {
        if (m_session.original().empty())
        {
            QMessageBox::information(this, "Export", "There is no audio to export.");
            return;
        }

        QString path = QFileDialog::getSaveFileName(this, "Export",
            QDir::homePath() + "/export.wav", tr("WAV files (*.wav)"));
        if (path.isEmpty())
            return;
        if (!path.endsWith(".wav", Qt::CaseInsensitive))
            path += ".wav";

        QApplication::setOverrideCursor(Qt::WaitCursor);
        std::vector<double> full = m_session.renderFull(m_samples, m_regionFirst,
            static_cast<std::size_t>(m_countSlider->value()), m_remainderBox->isChecked());
        QApplication::restoreOverrideCursor();

        for (double& sample : full)
            sample = std::clamp(sample, -1.0, 1.0);

        AudioFile<double> audio;
        audio.setAudioBuffer({std::move(full)}); // One channel
        audio.setSampleRate(m_sampleRate);
        audio.setBitDepth(16);

        std::vector<std::uint8_t> data;
        if (audio.getNumSamplesPerChannel() == 0 || !audio.saveToMemory(data))
        {
            QMessageBox::warning(this, "Export", "Unable to create the WAV data.");
            return;
        }

        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)
            || file.write(reinterpret_cast<const char*>(data.data()), static_cast<qint64>(data.size())) < 0
            || !file.commit())
        {
            QMessageBox::warning(this, "Export", "Unable to export. " + file.errorString());
        }
    }
}
