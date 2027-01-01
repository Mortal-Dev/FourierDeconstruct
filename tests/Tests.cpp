#include <QTemporaryFile>
#include <QTest>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include "dsp/Session.h"
#include "io/ProjectData.h"

using namespace fourier;

namespace
{
    constexpr uint32_t kRate = 1000;

    // 50 Hz at 0.5 plus 120 Hz at 0.25, one second long
    std::vector<double> makeSignal()
    {
        std::vector<double> samples(kRate);
        for (std::size_t i = 0; i < samples.size(); ++i)
        {
            const double t = 2.0 * std::numbers::pi * static_cast<double>(i) / kRate;
            samples[i] = 0.5 * std::cos(50 * t) + 0.25 * std::cos(120 * t);
        }
        return samples;
    }

    bool matches(const std::vector<double>& a, const std::vector<double>& b)
    {
        if (a.size() != b.size())
            return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (std::abs(a[i] - b[i]) > 1e-9)
                return false;
        return true;
    }
}

namespace
{
    class Tests : public QObject
    {
        Q_OBJECT
    private slots:
        static void findsStrongestWaves()
        {
            dsp::Session session;
            session.analyze(makeSignal(), kRate);
            const auto& waves = session.waves();
            QCOMPARE(waves[0].original.frequency, 50.0);
            QVERIFY(std::abs(waves[0].original.amplitude - 0.5) < 1e-9);
            QCOMPARE(waves[1].original.frequency, 120.0);
        }

        static void uneditedRenderMatchesOriginal()
        {
            dsp::Session session;
            session.analyze(makeSignal(), kRate);
            QVERIFY(matches(session.render(dsp::Session::kMaxWaves, true), makeSignal()));
        }

        static void soloKeepsOnlyThatWave()
        {
            dsp::Session session;
            session.analyze(makeSignal(), kRate);
            session.waves()[0].solo = true;
            const auto output = session.render(dsp::Session::kMaxWaves, true);
            QVERIFY(std::abs(output[0] - 0.5) < 1e-9);
        }

        static void projectSurvivesSaveAndLoad()
        {
            io::ProjectData saved(makeSignal(), {0.1, -0.2, 0.3}, kRate);
            dsp::EditableWave wave;
            wave.edited = {.frequency = 75.0, .amplitude = 0.4, .phase = 1.0};
            wave.muted = true;
            saved.projectState = {.first = 10, .count = 500, .waveCount = 1,
                .keepRemainder = false, .waves = {wave}};
            const auto bytes = saved.serialize();

            QTemporaryFile file;
            QVERIFY(file.open());
            file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
            file.flush();

            const io::ProjectData loaded(file);
            QCOMPARE(loaded.getSampleRate(), kRate);
            QVERIFY(matches(loaded.getOriginalSamples(), makeSignal()));
            QCOMPARE(loaded.getEditedSamples().size(), std::size_t{3});
            QCOMPARE(loaded.projectState.waves.size(), std::size_t{1});
            QCOMPARE(loaded.projectState.waves[0].edited.frequency, 75.0);
            QVERIFY(loaded.projectState.waves[0].muted);
            QVERIFY(!loaded.projectState.keepRemainder);
        }

        static void rejectsInvalidFile()
        {
            QTemporaryFile file;
            QVERIFY(file.open());
            file.write("not a project");
            file.flush();
            QVERIFY_THROWS_EXCEPTION(std::runtime_error, io::ProjectData{file});
        }
    };
}

QTEST_GUILESS_MAIN(Tests)
#include "tests.moc"
