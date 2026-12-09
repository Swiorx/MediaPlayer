
#ifndef OOP_VIDEOFILE_H
#define OOP_VIDEOFILE_H

#include "mediaFile.h"

#include <string>

class VideoFile: public mediaFile
{
private:
    int width;
    int height;
    float fps;
    bool hasAudioTrack;

    static const bool registered;

protected:
    void doPrintDetails(std::ostream &os) const override;
    void doPreparePlayback(const PlayerSettings& settings, std::ostream &os) const override;
    void doCollectAnalysis(PlaylistAnalysisStats& stats) const override;


public:
    VideoFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, int width = 1920, int height = 1080, float fps = 25.0f, bool hasAudioTrack = true);

    std::unique_ptr<mediaFile> clone() const override;

    bool scanMedia() override;
    double calculateBitrate() const override;
    std::string getMediaCategory() const override;
    bool supportsVisualPlayback() const override;

    bool isHD() const;
    std::string getResolutionLabel() const;
};

#endif //OOP_VIDEOFILE_H