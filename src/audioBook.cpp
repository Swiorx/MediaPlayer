
#include "audioBook.h"
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include "playerSettings.h"

const bool AudioBook::registered = mediaFactory::registerType({".m4b"}, [](const std::string &name, const std::string &path, const std::string &type, int dur, int size)
{
    return std::make_unique<AudioBook>(name, path, type, dur, size);
});

AudioBook::AudioBook(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, const std::string &author, const std::string &narrator, int chapterCount) : mediaFile(fileName, filePath, fileType, durationVal, fileSizeVal), author(author), narrator(narrator), chapterCount(chapterCount)
{
    if (chapterCount <= 0)
    {
        throw InvalidMediaException(fileName, "Numarul de capitole trebuie sa fie pozitiv");
    }
}

std::unique_ptr<mediaFile> AudioBook::clone() const
{
    return std::make_unique<AudioBook>(*this);
}

void AudioBook::doPrintDetails(std::ostream& os) const
{
    os << "AudioBook: " << author << " (Narator: " << narrator << ")" << " Capitole:" << chapterCount << "(" << getAverageChapterDurationSec() << "s/capitol)" << "\n";
}

bool AudioBook::scanMedia()
{
    setCodecName("aac-m4b-chapters");
    return true;
}

double AudioBook::calculateBitrate() const
{
    const double rawKbps = static_cast<double>(getFileSize()) * 8.0 / static_cast<double>(getDuration());
    return rawKbps;
}

std::string AudioBook::getMediaCategory() const
{
    return "AudioBook";
}

bool AudioBook::supportsVisualPlayback() const
{
    return false;
}

void AudioBook::doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const
{
    const int effectiveDuration = settings.calculateEffectiveDuration(getDuration());
    os << "Pregatire AudioBook: " << getFileName() << " (" << chapterCount << " capitole)" << " Viteza: " << settings.getPlaybackSpeed() << "x Durata: " << effectiveDuration << "s" << "\n";
}

void AudioBook::doCollectAnalysis(PlaylistAnalysisStats& stats) const
{
    stats.audiobooks++;
}

int AudioBook::getAverageChapterDurationSec() const
{
    return getDuration() / chapterCount;
}
