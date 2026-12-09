#ifndef OOP_MEDIAFILE_H
#define OOP_MEDIAFILE_H

#include <iostream>
#include <string>
#include <memory>

class PlayerSettings;

struct PlaylistAnalysisStats
{
    int hdVideos = 0;
    int losslessAudio = 0;
    int podcastRemainingSec = 0;
    int audiobooks = 0;
    int otherCount = 0;
};

class mediaFile
{
private:
    std::string fileName;
    std::string filePath;
    std::string fileType;
    int duration;
    int fileSize;
    std::string codecName;

    static int totalMediaCreated;
    static int activeMediaCount;

protected:
    mediaFile(const mediaFile &other);
    mediaFile &operator=(const mediaFile &other);
    void setCodecName(const std::string &codec);

    virtual void doPrintDetails(std::ostream &os) const = 0;
    virtual void doPreparePlayback(const PlayerSettings &settings, std::ostream &os) const = 0;
    virtual void doCollectAnalysis(PlaylistAnalysisStats &stats) const;

public:
    mediaFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal);
    virtual ~mediaFile();

    virtual std::unique_ptr<mediaFile> clone() const = 0;

    void printDetails(std::ostream &os) const;
    void preparePlayback(const PlayerSettings &settings, std::ostream &os) const;
    void collectAnalysis(PlaylistAnalysisStats &stats) const;

    virtual bool scanMedia() = 0;
    virtual double calculateBitrate() const = 0;
    virtual std::string getMediaCategory() const = 0;
    virtual bool supportsVisualPlayback() const = 0;

    void writeToCatalog(const std::string &catalogPath) const;

    std::string formatDuration() const;
    std::string formatFileSize() const;


    bool operator==(const mediaFile &other) const;
    bool operator<(const mediaFile &other) const;

    const std::string &getFileName() const;
    const std::string &getFilePath() const;
    const std::string &getFileType() const;
    const std::string &getCodecName() const;
    int getDuration() const;
    int getFileSize() const;

    static int getTotalMediaCreated();
    static int getActiveMediaCount();

    friend std::ostream &operator<<(std::ostream &os, const mediaFile &file);
};
#endif //OOP_MEDIAFILE_H
