
#include "videoFile.h"
#include "mediaDecoder.h"
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include "playerSettings.h"

#include <filesystem>
#include <fstream>
#include <minimp4.h>
#include <mkvparser/mkvparser.h>
#include <mkvparser/mkvreader.h>

const bool VideoFile::registered = mediaFactory::registerType({".mp4", ".mkv"}, [](const std::string &name, const std::string &path, const std::string &type, int dur, int size)
{
    return std::make_unique<VideoFile>(name, path, type, dur, size);
});

VideoFile::VideoFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, int width, int height, float fps, bool hasAudioTrack) : mediaFile(fileName, filePath, fileType, durationVal, fileSizeVal), width(width), height(height), fps(fps), hasAudioTrack(hasAudioTrack)
{
    if (width <= 0 || height <= 0 || fps <= 0.0f)
    {
        throw InvalidMediaException(fileName, "Rezolutie sau FPS invalid pentru fisierul video.");
    }
}

std::unique_ptr<mediaFile> VideoFile::clone() const
{
    return std::make_unique<VideoFile>(*this);
}

void VideoFile::doPrintDetails(std::ostream& os) const
{
    os << "Profil video: " << getResolutionLabel() << " " << fps << " FPS" << " Pista audio: " << (hasAudioTrack ? "da" : "nu") << "\n";
}

bool VideoFile::scanMedia()
{
    const std::string path = getFilePath().empty() ? (getFileName() + getFileType()) : getFilePath();

    if (getFileType() == ".mp4")
    {
        setCodecName("h264");
        std::ifstream inFile(std::filesystem::path(path), std::ios::binary | std::ios::ate);
        if (inFile.is_open())
        {
            const std::streamsize fSize = inFile.tellg();
            inFile.seekg(0, std::ios::beg);
            if (fSize > 16)
            {
                mp4MemoryBuffer mp4Buf{&inFile, static_cast<int64_t>(fSize)};
                MP4D_demux_t mp4{};
                if (MP4D_open(&mp4, minimp4Read, &mp4Buf, mp4Buf.size))
                {
                    bool hasVideo = false;
                    bool hasAAC = false;
                    for (unsigned int i = 0; i < mp4.track_count; i++)
                    {
                        if (mp4.track[i].handler_type == MP4D_HANDLER_TYPE_VIDE)
                        {
                            hasVideo = true;
                            if (mp4.track[i].SampleDescription.video.width > 0 && mp4.track[i].SampleDescription.video.height > 0)
                            {
                                width = mp4.track[i].SampleDescription.video.width;
                                height = mp4.track[i].SampleDescription.video.height;
                            }
                        }
                        else if (mp4.track[i].handler_type == MP4D_HANDLER_TYPE_SOUN)
                        {
                            hasAAC = true;
                        }
                    }
                    hasAudioTrack = hasAAC;
                    setCodecName((hasVideo && hasAAC) ? "h264+aac" : (hasAAC ? "aac" : "h264"));
                    MP4D_close(&mp4);
                }
            }
        }
        return true;
    }
    if (getFileType() == ".mkv")
    {
        setCodecName("h264/matroska");
        mkvparser::MkvReader reader;
        if (reader.Open(path.c_str()) == 0)
        {
            long long pos = 0;
            mkvparser::Segment *pSegment = nullptr;
            if (mkvparser::Segment::CreateInstance(&reader, pos, pSegment) == 0 && pSegment != nullptr)
            {
                if (pSegment->Load() >= 0)
                {
                    const mkvparser::Tracks *pTracks = pSegment->GetTracks();
                    if (pTracks != nullptr)
                    {
                        for (unsigned int i = 0; i < pTracks->GetTracksCount(); i++)
                        {
                            const mkvparser::Track *pTrack = pTracks->GetTrackByIndex(i);
                            if (pTrack != nullptr && pTrack->GetType() == mkvparser::Track::kVideo && pTrack->GetCodecId() != nullptr)
                            {
                                setCodecName(pTrack->GetCodecId());
                                break;
                            }
                        }
                    }
                }
                delete pSegment;
            }
            reader.Close();
        }
        return true;
    }

    setCodecName("video_nespecificat");
    return false;
}

double VideoFile::calculateBitrate() const
{
    const double rawKbps = static_cast<double>(getFileSize()) * 8.0 / static_cast<double>(getDuration());
    const double containerOverhead = hasAudioTrack ? 0.92 : 0.95;
    return rawKbps * containerOverhead;
}

std::string VideoFile::getMediaCategory() const
{
    return "Video";
}

bool VideoFile::supportsVisualPlayback() const
{
    return true;
}

void VideoFile::doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const
{
    const int effectiveDuration = settings.calculateEffectiveDuration(getDuration());
    os << "Pregatire redare video (" << getResolutionLabel() << ") rezolutie: " << getResolutionLabel() << " Durata: " << effectiveDuration << " seconds)\n" << "s\n";
}

bool VideoFile::isHD() const
{
    return width >= 1280 && height >= 720;
}

void VideoFile::doCollectAnalysis(PlaylistAnalysisStats& stats) const
{
    if(isHD())
    {
        stats.hdVideos++;
    }
}

std::string VideoFile::getResolutionLabel() const
{
    return std::to_string(width) + "x" + std::to_string(height);
}
