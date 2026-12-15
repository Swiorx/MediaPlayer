#ifndef OOP_PLAYLISTMANAGER_H
#define OOP_PLAYLISTMANAGER_H

#include <string>
#include <deque>
#include <iostream>
#include <vector>
#include <memory>

#include "playerSettings.h"
#include "playlist.h"
#include "mediaFile.h"

class PlaylistManager
{
private:
    std::string configFile = "configFile.config";
    std::string folderPath;
    std::vector<std::unique_ptr<mediaFile>> mediaList;
    std::deque<std::unique_ptr<mediaFile>> mediaPlaylist;
    std::unique_ptr<mediaFile> currentMedia;
    Playlist favouritePlaylist;
    std::vector<Playlist> savedPlaylists;
    PlayerSettings settings;


public:
    explicit PlaylistManager(std::string configFile, const PlayerSettings &settings = PlayerSettings{});
    PlaylistManager(const PlaylistManager &other);
    PlaylistManager(PlaylistManager &&other) noexcept = default;
    PlaylistManager &operator=(PlaylistManager other);
    ~PlaylistManager() = default;

    friend void swap(PlaylistManager &first, PlaylistManager &second) noexcept;

    void loadDefaultConfig();
    void saveConfig(const std::string &path = "") const;
    void updateFolderPath(const std::string& newPath);
    void updateMediaList();

    void loadCatalog(const std::string &catalogPath, Playlist &targetPlaylist);
    void loadPlaylistsFile(const std::string &playlistsPath);
    void savePlaylistsFile(const std::string &playlistsPath) const;

    void addMediaToLibrary(std::unique_ptr<mediaFile> file);
    bool addFavouriteByIndex(std::size_t index);

    void addSavedPlaylist(Playlist playlist);
    bool removeSavedPlaylist(std::size_t index);
    bool addTrackToSavedPlaylist(std::size_t playlistIndex, std::size_t mediaIndex);
    Playlist *getSavedPlaylistMutable(std::size_t index);
    Playlist &getFavouritePlaylistMutable();

    const mediaFile *playNextInQueue(std::ostream &os = std::cout);
    const mediaFile *selectTrackByIndex(std::size_t index, std::ostream &os = std::cout);

    int getEffectiveLibraryDuration() const;
    int getLibraryTotalSizeKB() const;
    int getQueueCount() const;
    void clearQueue();
    void printLibrarySummary(std::ostream &os) const;

    const std::string& getFolderPath() const;
    const std::vector<std::unique_ptr<mediaFile>> &getMediaList() const;
    const Playlist &getFavouritePlaylist() const;
    const std::vector<Playlist> &getSavedPlaylists() const;
    const PlayerSettings &getSettings() const;
    void updateSettings(const PlayerSettings &newSettings);

    friend std::ostream &operator<<(std::ostream &os, const PlaylistManager &manager);


};

#endif //OOP_PLAYLISTMANAGER_H
