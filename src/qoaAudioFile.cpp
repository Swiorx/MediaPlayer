
#include "qoaAudioFile.h"
#include "mediaFactory.h"
#include "playerSettings.h"

const bool qoaAudioFile::registered = mediaFactory::registerType({".qoa"}, [](const std::string &name, const std::string &path, const std::string &type, int dur, int size)
{
    return std::make_unique<qoaAudioFile>(name, path, type, dur, size);
});

qoaAudioFile::qoaAudioFile(const std::string& fileName, const std::string& filePath, const std::string& fileType, int durationVal, int fileSizeVal) : mediaFile(fileName, filePath, fileType, durationVal, fileSizeVal) {}

std::unique_ptr<mediaFile> qoaAudioFile::clone() const
{
    return std::make_unique<qoaAudioFile>(*this);
}

void qoaAudioFile::doPrintDetails(std::ostream& os) const
{
    os << "QOA Audio";
}

bool qoaAudioFile::scanMedia()
{
    setCodecName("qoa");
    return true;
}

double qoaAudioFile::calculateBitrate() const
{
    return static_cast<double>(getFileSize()) * 8.0 / static_cast<double>(getDuration());
}

std::string qoaAudioFile::getMediaCategory() const
{
    return "QoaAudio";
}

bool qoaAudioFile::supportsVisualPlayback() const
{
    return false;
}

void qoaAudioFile::doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const
{
    const int effectiveDuration = settings.calculateEffectiveDuration(getDuration());
    os << "Pregatire Qoa: " << getFileName() << " Durata: " << effectiveDuration << "s\n";
}
