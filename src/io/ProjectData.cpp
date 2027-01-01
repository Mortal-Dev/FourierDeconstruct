#include "ProjectData.h"

#include <qfileinfo.h>

fourier::io::ProjectData::ProjectData(QFile& file)
{
    // Read file and format raw data
    const auto fail = [&file](const std::string& reason)
    {
        const QFileInfo fileInfo(file);
        const std::string filePath = fileInfo.absoluteFilePath().toStdString();
        throw std::runtime_error(reason + " " + filePath);
    };

    if (!file.isOpen() && !file.open(QIODevice::ReadOnly))
        fail("Could not open");

    if (!file.seek(0))
        fail("Could not seek in");

    const QByteArray bytes = file.readAll();
    const std::vector<std::uint8_t> data(bytes.begin(), bytes.end());

    if (data.size() < headerOffset)
        fail("Incorrect file format in");

    // Get header info
    const auto sampleRate = qFromBigEndian<std::uint32_t>(data.data());
    const auto originalSampleSizeBytes = qFromBigEndian<std::uint64_t>(data.data() + 4);
    const auto editedSampleSizeBytes = qFromBigEndian<std::uint64_t>(data.data() + 12);

    const std::size_t available = data.size() - headerOffset;
    if (originalSampleSizeBytes > available
        || editedSampleSizeBytes > available - originalSampleSizeBytes
        || originalSampleSizeBytes % sizeof(double) != 0
        || editedSampleSizeBytes % sizeof(double) != 0)
        fail("Incorrect file format in");

    m_sampleRate = sampleRate;

    const auto payload = std::span(data).subspan(headerOffset);
    const auto originalSample = payload.subspan(0, originalSampleSizeBytes);
    const auto editedSample = payload.subspan(originalSampleSizeBytes, editedSampleSizeBytes);

    // Process original and edited sample
    m_originalSamples.reserve(originalSample.size() / sizeof(double));
    for (std::size_t i = 0; i < originalSample.size(); i += sizeof(double))
        m_originalSamples.push_back(qFromBigEndian<double>(originalSample.data() + i));

    m_editedSamples.reserve(editedSample.size() / sizeof(double));
    for (std::size_t i = 0; i < editedSample.size(); i += sizeof(double))
        m_editedSamples.push_back(qFromBigEndian<double>(editedSample.data() + i));

    // Read the wave settings that follow the samples
    const auto stateStart = static_cast<qsizetype>(
        headerOffset + originalSampleSizeBytes + editedSampleSizeBytes);
    QDataStream in(bytes.sliced(stateStart));
    in.setVersion(QDataStream::Qt_6_0);

    quint32 size = 0;
    in >> projectState.first >> projectState.count >> projectState.waveCount >> projectState.keepRemainder >> size;
    if (in.status() != QDataStream::Ok || size > dsp::Session::kMaxWaves)
        fail("Incorrect file format in");

    projectState.waves.resize(size);
    for (auto& w : projectState.waves)
        in >> w.edited.frequency >> w.edited.amplitude >> w.edited.phase >> w.muted >> w.solo;

    if (in.status() != QDataStream::Ok)
        fail("Incorrect file format in");
}

fourier::io::ProjectData::ProjectData(const std::vector<double>& originalSamples,
    const std::vector<double>& editedSamples, const uint32_t sampleRate)
{
    m_originalSamples = originalSamples;
    m_editedSamples = editedSamples;
    m_sampleRate = sampleRate;
}

std::vector<uint8_t> fourier::io::ProjectData::serialize()
{
    std::vector<uint8_t> serializedData;
    serializedData.reserve(headerOffset
        + (m_originalSamples.size() + m_editedSamples.size()) * sizeof(double));

    // Serialize header (sizes are in bytes)
    appendBigEndian<uint32_t>(serializedData, m_sampleRate);
    appendBigEndian<uint64_t>(serializedData, m_originalSamples.size() * sizeof(double));
    appendBigEndian<uint64_t>(serializedData, m_editedSamples.size() * sizeof(double));

    // Serialize original and edited samples
    for (const double originalSample : m_originalSamples)
        appendBigEndian<double>(serializedData, originalSample);

    for (const double editedSample : m_editedSamples)
        appendBigEndian<double>(serializedData, editedSample);

    // Serialize wave settings
    QByteArray extra;
    QDataStream out(&extra, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_6_0);
    out << projectState.first << projectState.count << projectState.waveCount << projectState.keepRemainder
        << static_cast<quint32>(projectState.waves.size());
    for (const auto& editableWave : projectState.waves)
        out << editableWave.edited.frequency << editableWave.edited.amplitude << editableWave.edited.phase
        << editableWave.muted << editableWave.solo;

    serializedData.insert(serializedData.end(), extra.begin(), extra.end());
    return serializedData;
}

const std::vector<double>& fourier::io::ProjectData::getOriginalSamples() const
{
    return m_originalSamples;
}

const std::vector<double>& fourier::io::ProjectData::getEditedSamples() const
{
    return m_editedSamples;
}

uint32_t fourier::io::ProjectData::getSampleRate() const
{
    return m_sampleRate;
}
