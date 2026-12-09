
#ifndef OOP_AUDIOBOOK_H
#define OOP_AUDIOBOOK_H

#include "mediaFile.h"
#include <string>

class AudioBook : public mediaFile
{
private:
    std::string author;
    std::string narrator;
    int chapterCount;

    static const bool registered;

protected:
    void doPrintDetails(std::ostream& os) const override;
    void doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const override;
    void doCollectAnalysis(PlaylistAnalysisStats& stats) const override;

public:
    AudioBook(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal, const std::string &author = "Autor Necunoscut", const std::string &narrator = "Narator Necunoscut", int chaptercount = 1);

    std::unique_ptr<mediaFile> clone() const override;

    bool scanMedia() override;
    double calculateBitrate() const override;
    std::string getMediaCategory() const override;
    bool supportsVisualPlayback() const override;

    int getAverageChapterDurationSec() const;
};
#endif //OOP_AUDIOBOOK_H