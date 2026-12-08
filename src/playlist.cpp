//
// Created by swior on 02.11.2026.
//
#include "playlist.h"
#include <algorithm>
#include <fstream>
#include <cctype>
#include <numeric>

#include "audioFile.h"
#include "mediaExceptions.h"
#include "podcastEpisode.h"
#include "videoFile.h"


Playlist::Playlist() : name("Playlist-ul meu"), repeatAll(false) {}

Playlist::Playlist(const std::string &name, bool repeatAll) : name(name), repeatAll(repeatAll) {}

Playlist::Playlist(const Playlist &other) : name(other.name), repeatAll(other.repeatAll)
{
    for (const auto &item : other.files)
    {
        if (item)
        {
            files.push_back(item->clone());
        }
    }
}

Playlist &Playlist::operator=(Playlist other)
{
    swap(*this, other);
    return *this;
}

void swap(Playlist &first, Playlist &second) noexcept
{
    using std::swap;
    swap(first.name, second.name);
    swap(first.files, second.files);
    swap(first.repeatAll, second.repeatAll);
}
int Playlist::findIndexByName(const std::string& fileName) const
{
    for (std::size_t i = 0; i < files.size(); ++i)
    {
        if (files[i] && files[i]->getFileName() == fileName)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void Playlist::addFile(std::unique_ptr<mediaFile> file)
{
    if (!file) return;
    if (findIndexByName(file->getFileName()) == -1)
    {
        files.push_back(std::move(file));
    }
}

void Playlist::addFile(const mediaFile &file)
{
    addFile(file.clone());
}

void Playlist::addFilePlayNext(std::unique_ptr<mediaFile> file)
{
    if (!file) return;

    const int existingIndex = findIndexByName(file->getFileName());
    if (existingIndex != -1)
    {
        files.erase(files.begin() + existingIndex);
    }
    files.push_front(std::move(file));
}

bool Playlist::removeFile(const std::string& fileName)
{
    const int index = findIndexByName(fileName);
    if (index >= 0)
    {
        files.erase(files.begin() + index);
        return true;
    }
    return false;
}

void Playlist::playAndRotate(const PlayerSettings &settings, std::ostream &os)
{
    if (files.empty())
    {
        os << "Playlist gol \n";
        return;
    }

    std::unique_ptr<mediaFile> current = std::move(files.front());
    files.pop_front();

    current->preparePlayback(settings, os);
    current->printDetails(os);

    if (repeatAll)
    {
        files.push_back(std::move(current));
    }
}

int Playlist::getTotalDuration() const
{
    return std::accumulate(files.begin(), files.end(), 0, [](int sum, const std::unique_ptr<mediaFile> &item)
    {
        return sum + (item ? item->getDuration() : 0);
    });
}

void Playlist::sortByDuration(bool descending)
{
    std::sort(files.begin(), files.end(), [descending](const std::unique_ptr<mediaFile> &item1, const std::unique_ptr<mediaFile> &item2)
    {
        const int durA = item1 ? item1->getDuration() : 0;
        const int durB = item2 ? item2->getDuration() : 0;
        if (descending)
        {
            return durA > durB;
        }
        return durA < durB;
    });
}

Playlist Playlist::filterVideosOnly() const
{
    Playlist rez(name + " (Video)", repeatAll);
    for (const auto &f : files)
    {
        if (f && f->supportsVisualPlayback())
        {
            rez.addFile(f->clone());
        }
    }
    return rez;
}

Playlist Playlist::filterAudioOnly() const
{
    Playlist rez(name + " (Audio)", repeatAll);
    for (const auto &f : files)
    {
        if (f && !f->supportsVisualPlayback())
        {
            rez.addFile(f->clone());
        }
    }
    return rez;
}

Playlist Playlist::searchByName(const std::string& keyword) const
{
    Playlist rez(name + " (Cautare:" + keyword + ")", repeatAll);
    if (keyword.empty())
        return rez;

    std::string lowerKeyword = keyword;
    std::transform(lowerKeyword.begin(), lowerKeyword.end(), lowerKeyword.begin(), [](const unsigned char c){return std::tolower(c); });

    for (const auto &f : files)
    {
        if (!f) continue;
        std::string lowerName = f->getFileName();
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](const unsigned char c){return std::tolower(c); });
        if (lowerName.find(lowerKeyword) != std::string::npos)
        {
            rez.addFile(f->clone());
        }
    }
    return rez;
}

void Playlist::analyzePlaylist(std::ostream &os) const
{
    int hdVideos = 0;
    int losslessAudio = 0;
    int podcastRemainingSec = 0;
    int otherCount = 0;

    for (const auto &item : files)
    {
        if (!item)
        {
            continue;
        }
        if (const auto *video = dynamic_cast<const VideoFile *>(item.get()))
        {
            if (video->isHD())
            {
                ++hdVideos;
            }
        }
        else if (const auto *audio = dynamic_cast<const AudioFile *>(item.get()))
        {
            if (audio->isLossless())
            {
                ++losslessAudio;
            }
        }
        else if (const auto *podcast = dynamic_cast<const PodcastEpisode *>(item.get()))
        {
            podcastRemainingSec += podcast->getRemainingSeconds();
        }
        else
        {
            ++otherCount;
        }
    }

    os << "Analiza playlist '" << name << "': "<< "Video HD=" << hdVideos<< " Audio Lossless=" << losslessAudio<< " Podcast timp ramas=" << podcastRemainingSec << "s"<< " Alte tipuri extinse=" << otherCount << "\n";
}

int Playlist::getTotalFileSizeKB() const
{
    return std::accumulate(files.begin(), files.end(), 0, [](int sum, const std::unique_ptr<mediaFile> &item)
    {
        return sum + (item ? item->getFileSize() : 0);
    });
}

bool Playlist::containsFile(const std::string& fileName) const
{
    return (findIndexByName(fileName) != -1);
}

void Playlist::clear()
{
    files.clear();
}

void Playlist::exportToM3U(const std::string& outputPath) const
{
    std::ofstream out(outputPath);
    if (!out.is_open())
    {
        throw FileIOException(outputPath, "Nu s-a putut crea fisierul de playlist M3U");
    }

    out<< "#EXTM3U\n";
    for (const auto &f : files)
    {
        if (!f)
        {
            continue;
        }
        out << "#EXTINF:" << f->getDuration() << "," << f->getFileName() << "\n";
        out << (f->getFilePath().empty() ? (f->getFileName() + f->getFileType()) : f->getFilePath()) << "\n";
    }
}

std::size_t Playlist::getFileCount() const
{
    return files.size();
}

const std::string &Playlist::getName() const
{
    return name;
}

bool Playlist::isRepeatAll() const
{
    return repeatAll;
}

const mediaFile *Playlist::getFrontFile() const
{
    return files.empty() ? nullptr : files.front().get();
}

const std::deque<std::unique_ptr<mediaFile>> &Playlist::getFiles() const
{
    return files;
}

bool Playlist::toggleRepeatAll()
{
    repeatAll = !repeatAll;
    return repeatAll;
}

std::ostream &operator<<(std::ostream &os, const Playlist &playlist)
{
    os << "Nume Playlist: " << playlist.getName() << " Fisiere: " << playlist.files.size() << " Durata totala: " << playlist.getTotalDuration() << " Repeat: " << playlist.isRepeatAll() << "\n";
    for (const auto &f : playlist.files)
    {
        if (f)
        {
            f->printDetails(os);
        }
    }
    return os;
}
