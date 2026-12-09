
#ifndef OOP_AUDIOFILE_H
#define OOP_AUDIOFILE_H

#include "mediaFile.h"

#include <string>

class AudioFile : public mediaFile
{
private:
    int sampleRate;
    int channels;
    bool lossless;

    static const bool registered;

protected:
    void doPrintDetails(std::ostream& os) const override;
    void doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const override;
    void doCollectAnalysis(PlaylistAnalysisStats& stats) const override;


public:
    AudioFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, int sampleRate = 44100, int channels = 2, bool lossless = false);

    std::unique_ptr<mediaFile> clone() const override;

    bool scanMedia() override;
    double calculateBitrate() const override;
    std::string getMediaCategory() const override;
    bool supportsVisualPlayback() const override;

    bool isLossless() const;
    std::string describeAudioProfile() const;
};
#endif //OOP_AUDIOFILE_H