
#ifndef OOP_QOAAUDIOFILE_H
#define OOP_QOAAUDIOFILE_H
#include "mediaFile.h"
#include <string>

class qoaAudioFile : public mediaFile
{
private:
    static const bool registered;

protected:
    void doPrintDetails(std::ostream& os) const override;
    void doPreparePlayback(const PlayerSettings& settings, std::ostream& os) const override;

public:
    qoaAudioFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal);

    std::unique_ptr<mediaFile> clone() const override;

    bool scanMedia() override;
    double calculateBitrate() const override;
    std::string getMediaCategory() const override;
    bool supportsVisualPlayback() const override;
};
#endif //OOP_QOAAUDIOFILE_H