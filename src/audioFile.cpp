
#include "audioFile.h"
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include "playerSettings.h"

#include <sstream>

const bool AudioFile::registered = mediaFactory::registerType({".mp3", ".wav"}, [](const std::string &name, const std::string &path, const std::string &type, int dur, int size)
{
    return std::make_unique<AudioFile>(name, path, type, dur, size);
});

AudioFile::AudioFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, int sampleRate, int channels, bool lossless) : mediaFile(fileName, filePath, fileType, durationVal, fileSizeVal), sampleRate(sampleRate), channels(channels), lossless(lossless || fileType == ".wav")
{
    if (sampleRate <= 0 || channels <= 0) throw InvalidMediaException(fileName, "Parametri audio gresiti (sampleRate/channels)");
}

std::unique_ptr<mediaFile> AudioFile::clone() const
{
    return std::make_unique<AudioFile>(*this);
}

void AudioFile::doPrintDetails(std::ostream& os) const
{
    os << "Profil audio: " << describeAudioProfile() << "\n";
}

bool AudioFile::scanMedia()
{
    if (getFileType() == ".wav")
    {
        setCodecName("pcm_s16le");
        lossless = true;
        sampleRate = 48000;
        return true;
    }
    if (getFileType() == ".mp3")
    {
        setCodecName("mp3");
        lossless = false;
        sampleRate = 44100;
        return true;
    }
    setCodecName("audio_generic");
    return false;
}

double AudioFile::calculateBitrate() const
{
    const double rawKbps = static_cast<double>(getFileSize()) * 8.0 / static_cast<double>(getDuration());
    return lossless ? rawKbps : rawKbps * 0.96;
}

std::string AudioFile::getMediaCategory() const
{
    return "Audio";
}

bool AudioFile::supportsVisualPlayback() const
{
    return false;
}

void AudioFile::doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const
{
    const int effectiveDuration = settings.calculateEffectiveDuration(getDuration());
    os << "Preagtire redare audio (" << describeAudioProfile() << ") Volum: " << settings.getVolume() << "% Durata efectiva: " << effectiveDuration << "s\n";
}

bool AudioFile::isLossless() const
{
    return lossless;
}

void AudioFile::doCollectAnalysis(PlaylistAnalysisStats& stats) const
{
    if (isLossless())
    {
        stats.losslessAudio++;
    }
}

std::string AudioFile::describeAudioProfile() const
{
    std::ostringstream oss;
    oss << sampleRate << "Hz, " << channels << " ch, " << (lossless ? "Lossless" : "Lossy");
    return oss.str();
}
