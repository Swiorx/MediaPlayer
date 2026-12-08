
#include "podcastEpisode.h"
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include "playerSettings.h"

const bool PodcastEpisode::registered = mediaFactory::registerType({".ogg"}, [](const std::string &name, const std::string &path, const std::string &type, int dur, int size)
{
    return std::make_unique<PodcastEpisode>(name, path, type, dur, size);
});

PodcastEpisode::PodcastEpisode(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, const std::string &showName, int episodeNumber, int resumeOffsetSec) : mediaFile(fileName, filePath, fileType, durationVal, fileSizeVal), showName(showName), episodeNumber(episodeNumber), resumeOffsetSec(resumeOffsetSec)
{
    if (episodeNumber <= 0 || resumeOffsetSec < 0 || resumeOffsetSec >= durationVal) throw InvalidMediaException(fileName, "Numar episod sau timp de resume invalid");
}

std::unique_ptr<mediaFile> PodcastEpisode::clone() const
{
    return std::make_unique<PodcastEpisode>(*this);
}

void PodcastEpisode::doPrintDetails(std::ostream& os) const
{
    os << "Podcast: " << showName << " Episod: " << episodeNumber << " Ramas: " << getRemainingSeconds() << "s\n";
}

bool PodcastEpisode::scanMedia()
{
    setCodecName(getFileType() == ".ogg" ? "vorbis/opus" : "aac-podcast");
    return true;
}

double PodcastEpisode::calculateBitrate() const
{
    const double rawKbps = static_cast<double>(getFileSize()) * 8.0 / static_cast<double>(getDuration());
    return rawKbps * 0.9;
}

std::string PodcastEpisode::getMediaCategory() const
{
    return "Podcast";
}

bool PodcastEpisode::supportsVisualPlayback() const
{
    return false;
}

void PodcastEpisode::preparePlayback(const PlayerSettings& settings, std::ostream& os) const
{
    const int remainingDuration = settings.calculateEffectiveDuration(getRemainingSeconds());
    os << "Pregatire podcast (" << showName << " #" << episodeNumber << ") Reluare de la " << resumeOffsetSec << "s" << "Timp ramas la viteza " << settings.getPlaybackSpeed() << "x: " << remainingDuration << "s" << "\n";
}

void PodcastEpisode::updateResumeOffset(int seconds)
{
    if (seconds < 0 || seconds >= getDuration())
    {
        throw InvalidMediaException(showName, "Timp de resume in afara duratei episodului");
    }
    resumeOffsetSec = seconds;
}

int PodcastEpisode::getRemainingSeconds() const
{
    return getDuration() - resumeOffsetSec;
}
