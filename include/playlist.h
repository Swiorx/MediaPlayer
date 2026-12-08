#ifndef OOP_PLAYLIST_H
#define OOP_PLAYLIST_H

#include <deque>
#include <string>
#include <cstddef>
#include <iostream>
#include <memory>
#include "mediaFile.h"

class PlayerSettings;

class Playlist
{
private:
    std::string name;
    std::deque<std::unique_ptr<mediaFile>> files;
    bool repeatAll;

    int findIndexByName(const std::string &fileName) const;

public:
    Playlist();
    explicit Playlist(const std::string &name, bool repeatAll = false);
    Playlist(const Playlist &other);
    Playlist(Playlist &&other) noexcept = default;
    Playlist &operator=(Playlist other);
    ~Playlist() = default;

    friend void swap(Playlist &first, Playlist &second) noexcept;

    void addFile(std::unique_ptr<mediaFile> file);
    void addFile(const mediaFile &file);
    void addFilePlayNext(std::unique_ptr<mediaFile> file);
    bool removeFile(const std::string &fileName);

    void playAndRotate(const PlayerSettings &settings, std::ostream &os = std::cout);
    int getTotalDuration() const;
    void sortByDuration(bool descending = true);
    Playlist filterVideosOnly() const;
    Playlist filterAudioOnly() const;
    Playlist searchByName(const std::string &keyword) const;

    void analyzePlaylist(std::ostream &os) const;
    int getTotalFileSizeKB() const;
    bool containsFile(const std::string &fileName) const;
    void clear();
    void exportToM3U(const std::string &outputPath) const;

    std::size_t getFileCount() const;
    const std::string &getName() const;
    bool isRepeatAll() const;
    const mediaFile *getFrontFile() const;
    const std::deque<std::unique_ptr<mediaFile>> &getFiles() const;
    bool toggleRepeatAll();

    friend std::ostream &operator<<(std::ostream &os, const Playlist &playlist);
};
#endif //OOP_PLAYLIST_H
