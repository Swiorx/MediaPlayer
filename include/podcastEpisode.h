
#ifndef OOP_PODCASTEPISODE_H
#define OOP_PODCASTEPISODE_H

#include "mediaFile.h"

#include <string>

class PodcastEpisode : public mediaFile
{
private:
    std::string showName;
    int episodeNumber;
    int resumeOffsetSec;

    static const bool registered;

protected:
    void doPrintDetails(std::ostream& os) const override;
    void doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const override;
    void doCollectAnalysis(PlaylistAnalysisStats& stats) const override;


public:
    PodcastEpisode(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, const std::string &showName = "Podcast", int episodeNumber = 1, int resumeOffsetSec = 0);

    std::unique_ptr<mediaFile> clone() const override;

    bool scanMedia() override;
    double calculateBitrate() const override;
    std::string getMediaCategory() const override;
    bool supportsVisualPlayback() const override;

    int getRemainingSeconds() const;
};
#endif //OOP_PODCASTEPISODE_H