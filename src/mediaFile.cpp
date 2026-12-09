#include "mediaFile.h"
#include "mediaExceptions.h"

#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <filesystem>



int mediaFile::totalMediaCreated = 0;
int mediaFile::activeMediaCount = 0;

mediaFile::mediaFile(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal) : fileName(fileName), filePath(filePath), fileType(fileType), duration(durationVal), fileSize(fileSizeVal), codecName("unscanned")
{
    if (fileName.empty())
    {
        throw InvalidMediaException("gol", "Numele fisierului nu poate fi gol");
    }

    if (fileType.empty() || fileType.front() != '.')
    {
        throw InvalidMediaException(fileName, "Extensia fisierului este invalida: "+ fileType);
    }
    if (duration <= 0)
    {
        throw InvalidMediaException(fileName, "Durata fisierului trebuie sa fie mai mare de 0");
    }
    if (fileSize <= 0)
    {
        throw InvalidMediaException(fileName, "Dimensiunea fisierului trebuie sa fie mai mare de 0");
    }

    totalMediaCreated++;
    activeMediaCount++;
}

mediaFile::mediaFile(const mediaFile &other) : fileName(other.fileName), filePath(other.filePath), fileType(other.fileType), duration(other.duration), fileSize(other.fileSize), codecName(other.codecName)
{
    totalMediaCreated++;
    activeMediaCount++;
}

mediaFile &mediaFile::operator=(const mediaFile &other)
{
    if (this != &other)
    {
        fileName = other.fileName;
        filePath = other.filePath;
        fileType = other.fileType;
        duration = other.duration;
        fileSize = other.fileSize;
        codecName = other.codecName;
    }
    return *this;
}

mediaFile::~mediaFile()
{
    activeMediaCount--;
}

void mediaFile::setCodecName(const std::string &codec)
{
    codecName = codec;
}

void mediaFile::printDetails(std::ostream& os) const
{
    os << "Detalii stream pentru: " << fileName << fileType << "\n";
    os << "Cale: " << (filePath.empty() ? "nespecificata" : filePath) << "\n";
    os << "Codec detectat: " << codecName << "\n";
    os << "Durata: " << formatDuration() << " (" << duration << "s), Marime: " << formatFileSize() << "\n";
    os << "Bitrate calculat: " << std::fixed << std::setprecision(2) << calculateBitrate() << " kbps\n";
    doPrintDetails(os);
}



void mediaFile::writeToCatalog(const std::string& catalogPath) const
{
    std::ofstream out(catalogPath, std::ios::app);
    if (!out.is_open()) throw FileIOException(catalogPath, "Nu s-a putut deschide catalogul pentru scriere.");
    const std::string resolvedPath = filePath.empty() ? ("./media/" + fileName + fileType) : filePath;
    out << fileName << " " << resolvedPath << " " << fileType << " " << duration << " " << fileSize << "\n";
    if (!out.good()) throw FileIOException(catalogPath, "Eroare la scrierea in catalog.");
}

std::string mediaFile::formatDuration() const
{
    const int m = duration / 60;
    const int s = duration % 60;

    const std::string minStr = (m<10) ? ("0" + std::to_string(m)) : std::to_string(m);
    const std::string secStr = (s<10) ? ("0" + std::to_string(s)) : std::to_string(s);

    return minStr + ":" + secStr;
}

std::string mediaFile::formatFileSize() const
{
    std::ostringstream oss;
    if (fileSize >= 1024)
    {
        const double sizeMb = static_cast<double>(fileSize) / 1024.0;
        oss << std::fixed << std::setprecision(2) << sizeMb << " MB";
    }
    else
    {
        oss << fileSize << " KB";
    }
    return oss.str();
}

bool mediaFile::operator==(const mediaFile &other) const
{
    return (fileName==other.fileName && fileType==other.fileType);
}

bool mediaFile::operator<(const mediaFile &other) const
{
    return (duration < other.duration);
}

const std::string &mediaFile::getFileName() const
{
    return fileName;
}
const std::string &mediaFile::getFilePath() const
{
    return filePath;
}

const std::string &mediaFile::getFileType() const
{
    return fileType;
}

int mediaFile::getDuration() const
{
    return duration;
}

int mediaFile::getFileSize() const
{
    return fileSize;
}

const std::string &mediaFile::getCodecName() const
{
    return codecName;
}

int mediaFile::getTotalMediaCreated()
{
    return totalMediaCreated;
}

int mediaFile::getActiveMediaCount()
{
    return activeMediaCount;
}

void mediaFile::preparePlayback(const PlayerSettings &settings, std::ostream &os) const
{
    doPreparePlayback(settings, os);
}

void mediaFile::doCollectAnalysis(PlaylistAnalysisStats& stats) const
{
    stats.otherCount++;
}

void mediaFile::collectAnalysis(PlaylistAnalysisStats& stats) const
{
    doCollectAnalysis(stats);
}

std::ostream &operator<<(std::ostream &os, const mediaFile &file)
{
    file.printDetails(os);
    return os;
}