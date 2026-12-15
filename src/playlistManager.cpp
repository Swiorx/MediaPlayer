//
// Created by swior on 21.10.2026.
//

#include "playlistManager.h"
#include <fstream>
#include <filesystem>
#include <cctype>
#include <algorithm>
#include <ostream>
#include <sstream>
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include <numeric>



PlaylistManager::PlaylistManager(std::string configFile, const PlayerSettings &settings) : configFile(std::move(configFile)), folderPath("./media"), favouritePlaylist("Playlist favorit", true), settings(settings)
{
    loadDefaultConfig();
    updateMediaList();
}

PlaylistManager::PlaylistManager(const PlaylistManager &other)
    : configFile(other.configFile),
      folderPath(other.folderPath),
      currentMedia(other.currentMedia ? other.currentMedia->clone() : nullptr),
      favouritePlaylist(other.favouritePlaylist),
      savedPlaylists(other.savedPlaylists),
      settings(other.settings)
{
    mediaList.reserve(other.mediaList.size());
    for (const auto &item : other.mediaList)
    {
        if (item)
        {
            mediaList.push_back(item->clone());
        }
    }
    for (const auto &item : other.mediaPlaylist)
    {
        if (item)
        {
            mediaPlaylist.push_back(item->clone());
        }
    }
}

PlaylistManager &PlaylistManager::operator=(PlaylistManager other)
{
    swap(*this, other);
    return *this;
}

void swap(PlaylistManager &first, PlaylistManager &second) noexcept
{
    using std::swap;
    swap(first.configFile, second.configFile);
    swap(first.folderPath, second.folderPath);
    swap(first.mediaList, second.mediaList);
    swap(first.mediaPlaylist, second.mediaPlaylist);
    swap(first.currentMedia, second.currentMedia);
    swap(first.favouritePlaylist, second.favouritePlaylist);
    swap(first.savedPlaylists, second.savedPlaylists);
    swap(first.settings, second.settings);
}

void PlaylistManager::loadDefaultConfig()
{
    std::ifstream file(configFile);
    if (!file.is_open())
    {
        std::string alt = "assets/" + configFile;
        file.open(alt);
        if (file.is_open())
        {
            configFile = alt;
        }
    }

    if (file.is_open())
    {
        std::string line;
        while (std::getline(file,line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            const auto eqPos = line.find('=');
            if (eqPos == std::string::npos)
            {
                continue;
            }
            std::string key = line.substr(0, eqPos);
            std::string value = line.substr(eqPos + 1);
            std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c){ return static_cast<char>(std::toupper(c)); });

            try
            {
                if (key == "FOLDER")
                {
                    folderPath = value;
                }
                else if (key == "VOLUME")
                {
                    settings.setVolume(std::stoi(value));
                }
                else if (key == "SPEED")
                {
                    settings.setPlaybackSpeed(std::stod(value));
                }
                else if (key == "WIDTH")
                {
                    settings.setCustomResolution(std::stoi(value), settings.getResolutionHeight());
                }
                else if (key == "HEIGHT")
                {
                    settings.setCustomResolution(settings.getResolutionWidth(), std::stoi(value));
                }
                else if (key == "FULLSCREEN")
                {
                    settings.setFullscreen(std::stoi(value) != 0);
                }
                else if (key == "PRESET")
                {
                    settings.applyResolutionPreset(value);
                }
            }
            catch (const std::exception &e)
            {
                std::cerr << "Avertisment configuratie (" << key << " " << e.what() << ")\n";
            }
        }
        if (folderPath.empty())
        {
            folderPath ="./media";
        }
    }
    else
    {
        folderPath = "./media";
        saveConfig();
    }
}

void PlaylistManager::saveConfig(const std::string& path) const
{
    const std::string &targetPath = path.empty() ? configFile : path;
    std::ofstream outFile(targetPath, std::ios::trunc);
    if (!outFile.is_open())
    {
        throw FileIOException(targetPath, "Nu s-a putut deschide fisierul de configuratie pentru salvare");
    }
    outFile << "FOLDER=" << folderPath << "\n";
    outFile << "VOLUME=" << settings.getVolume() << "\n";
    outFile << "SPEED=" << settings.getPlaybackSpeed() << "\n";
    outFile << "WIDTH=" << settings.getResolutionWidth() << "\n";
    outFile << "HEIGHT=" << settings.getResolutionHeight() << "\n";
    outFile << "FULLSCREEN=" << (settings.isFullscreen() ? "1" : "0") << "\n";
    outFile << "PRESET=" << settings.getResolutionPreset() << "\n";
}

void PlaylistManager::updateFolderPath(const std::string& newPath)
{
    folderPath = newPath;
    saveConfig();
    updateMediaList();
}


void PlaylistManager::updateMediaList()
{
    mediaList.clear();
    clearQueue();
    try
    {
        const std::filesystem::path parentMedia = std::filesystem::current_path().parent_path() / "media";
        if (std::filesystem::exists(parentMedia) && std::filesystem::exists(folderPath))
        {
            std::error_code ec;
            std::filesystem::copy(parentMedia, folderPath, std::filesystem::copy_options::skip_existing, ec);
        }

        if (std::filesystem::exists(folderPath) && std::filesystem::is_directory(folderPath))
        {
            for (const auto& entry : std::filesystem::directory_iterator(folderPath))
            {
                if (!entry.is_regular_file())
                {
                    continue;
                }
                std::string extension = entry.path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(), [](const unsigned char c){return std::tolower(c); });
                if (!mediaFactory::isExtensionSupported(extension)) continue;
                try
                {
                    auto newFile = mediaFactory::createFromFile(entry.path().string());
                    if (!newFile) continue;
                    addMediaToLibrary(std::move(newFile));
                }
                catch (const MediaPlayerException &e)
                {
                    std::cerr << "Avertisment scanare (" << entry.path().filename().string() << "): " << e.what() << "\n";
                }
            }
        }
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        throw FileIOException(folderPath, std::string("Eroare la parcurgerea directorului: ") + e.what());
    }
}

void PlaylistManager::loadCatalog(const std::string &catalogPath, Playlist &targetPlaylist)
{
    std::ifstream catalogIn(catalogPath);
    if (!catalogIn.is_open())
    {
        throw FileIOException(catalogPath, "Nu s-a putut deschide catalogul media");
    }

    std::string line;
    while (std::getline(catalogIn, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#')
        {
            continue;
        }

        std::istringstream iss(line);
        std::string name, path, type, durStr, sizeStr;
        if (std::getline(iss, name, '|') &&
            std::getline(iss, path, '|') &&
            std::getline(iss, type, '|') &&
            std::getline(iss, durStr, '|') &&
            std::getline(iss, sizeStr, '|'))
        {
            try
            {
                const int duration = std::stoi(durStr);
                const int sizeKB = std::stoi(sizeStr);
                auto item = mediaFactory::createFromExtension(name, path, type, duration, sizeKB);
                if (!item)
                {
                    continue;
                }
                item->scanMedia();
                targetPlaylist.addFile(item->clone());
                addMediaToLibrary(std::move(item));
            }
            catch (const std::exception &e)
            {
                std::cerr << "Avertisment catalog (" << name << "): " << e.what() << "\n";
            }
        }
    }
}

void PlaylistManager::loadPlaylistsFile(const std::string &playlistsPath)
{
    std::ifstream in(playlistsPath);
    if (!in.is_open())
    {
        throw FileIOException(playlistsPath, "Nu s-a putut deschide fisierul de playlist-uri.");
    }

    savedPlaylists.clear();
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#')
        {
            continue;
        }
        std::istringstream iss(line);
        std::string plName, repeatStr;
        if (std::getline(iss, plName, '|') &&
            std::getline(iss, repeatStr, '|'))
        {
            std::string itemsCsv;
            std::getline(iss, itemsCsv);
            Playlist pl(plName, repeatStr == "1");
            std::istringstream itemStream(itemsCsv);
            std::string itemName;
            while (std::getline(itemStream, itemName, ','))
            {
                if (itemName.empty()) continue;
                for (const auto &media : mediaList)
                {
                    if (media && media->getFileName() == itemName)
                    {
                        pl.addFile(media->clone());
                        break;
                    }
                }
            }
            if (plName == favouritePlaylist.getName())
            {
                favouritePlaylist = std::move(pl);
            }
            else
            {
                savedPlaylists.push_back(std::move(pl));
            }
        }
    }
}

void PlaylistManager::savePlaylistsFile(const std::string &playlistsPath) const
{
    std::ofstream out(playlistsPath, std::ios::trunc);
    if (!out.is_open())
    {
        throw FileIOException(playlistsPath, "Nu s-a putut deschide fisierul de playlist-uri pentru salvare.");
    }

    auto writePlaylistLine = [&out](const Playlist &pl)
    {
        out << pl.getName() << "|" << (pl.isRepeatAll() ? "1" : "0") << "|";
        const auto &files = pl.getFiles();
        for (std::size_t i = 0; i < files.size(); ++i)
        {
            if (files[i])
            {
                if (i > 0) out << ",";
                out << files[i]->getFileName();
            }
        }
        out << "\n";
    };

    writePlaylistLine(favouritePlaylist);
    for (const auto &pl : savedPlaylists)
    {
        writePlaylistLine(pl);
    }
}

const mediaFile *PlaylistManager::playNextInQueue(std::ostream &os)
{
    if (mediaPlaylist.empty())
    {
        os << "Coada este goala\n";
        currentMedia.reset();
        return nullptr;
    }
    currentMedia = std::move(mediaPlaylist.front());
    mediaPlaylist.pop_front();

    currentMedia->scanMedia();
    currentMedia->preparePlayback(settings, os);
    settings.displayPlayerScreen(
        currentMedia->getFileName() + currentMedia->getFileType(),
        currentMedia->getCodecName(),
        currentMedia->getDuration(),
        0,
        os);
    os << "Element din coada: " << *currentMedia;
    return currentMedia.get();
}

void PlaylistManager::addMediaToLibrary(std::unique_ptr<mediaFile> file)
{
    if (!file) return;

    for (const auto &existing : mediaList)
    {
        if (existing && *existing == *file)
        {
            return;
        }
    }

    mediaPlaylist.push_back(file->clone());
    mediaList.push_back(std::move(file));
}

bool PlaylistManager::addFavouriteByIndex(std::size_t index)
{
    if (index >= mediaList.size() || !mediaList[index])
    {
        return false;
    }
    favouritePlaylist.addFile(mediaList[index]->clone());
    return true;
}

void PlaylistManager::addSavedPlaylist(Playlist playlist)
{
    for (auto &existing : savedPlaylists)
    {
        if (existing.getName() == playlist.getName())
        {
            existing = std::move(playlist);
            return;
        }
    }
    savedPlaylists.push_back(std::move(playlist));
}

bool PlaylistManager::removeSavedPlaylist(std::size_t index)
{
    if (index >= savedPlaylists.size())
    {
        return false;
    }
    savedPlaylists.erase(savedPlaylists.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool PlaylistManager::addTrackToSavedPlaylist(std::size_t playlistIndex, std::size_t mediaIndex)
{
    if (playlistIndex >= savedPlaylists.size() || mediaIndex >= mediaList.size() || !mediaList[mediaIndex])
    {
        return false;
    }
    savedPlaylists[playlistIndex].addFile(mediaList[mediaIndex]->clone());
    return true;
}

Playlist *PlaylistManager::getSavedPlaylistMutable(std::size_t index)
{
    if (index >= savedPlaylists.size())
    {
        return nullptr;
    }
    return &savedPlaylists[index];
}

Playlist &PlaylistManager::getFavouritePlaylistMutable()
{
    return favouritePlaylist;
}

const mediaFile* PlaylistManager::selectTrackByIndex(std::size_t index, std::ostream& os)
{
    if (index >= mediaList.size() || !mediaList[index]) return nullptr;

    currentMedia = mediaList[index]->clone();
    currentMedia->preparePlayback(settings, os);
    return currentMedia.get();
}

int PlaylistManager::getEffectiveLibraryDuration() const
{
    const int totalSeconds = std::accumulate(mediaList.begin(), mediaList.end(), 0,[](int sum, const std::unique_ptr<mediaFile> &file)
    {
        return sum + (file ? file->getDuration() : 0);
    });

    return settings.calculateEffectiveDuration(totalSeconds);
}

int PlaylistManager::getLibraryTotalSizeKB() const
{
    return std::accumulate(mediaList.begin(), mediaList.end(), 0,[](int sum, const std::unique_ptr<mediaFile> &file)
    {
        return sum + (file ? file->getFileSize() : 0);
    });
}

int PlaylistManager::getQueueCount() const
{
    return static_cast<int>(mediaPlaylist.size());
}

void PlaylistManager::clearQueue()
{
    mediaPlaylist.clear();
}

void PlaylistManager::printLibrarySummary(std::ostream& os) const
{
    int videoCount = static_cast<int>(std::count_if(mediaList.begin(), mediaList.end(),[](const std::unique_ptr<mediaFile> &file)
    {
        return file && file->supportsVisualPlayback();
    }));
    const int audioCount = static_cast<int>(mediaList.size()) - videoCount;

    os << "Cale director: " << folderPath << "\n";
    os << "Fisiere video: " << videoCount << " Fisiere Audio: " << audioCount << "\n";
    os << "Spatiu total ocupat: " << getLibraryTotalSizeKB() << "KB" << "\n";
    os << "Durata totala: " << getEffectiveLibraryDuration() << "s la viteza " << settings.getPlaybackSpeed() << "\n";
    os << "Obiecte mediaFile: " << mediaFile::getTotalMediaCreated() << "\n";
    os << "Obiecte mediaFile active: " << mediaFile::getActiveMediaCount() << "\n";
    os << "Playlisturi salvate: " << savedPlaylists.size() << "\n";
}

const std::string& PlaylistManager::getFolderPath() const
{
    return folderPath;
}

const std::vector<std::unique_ptr<mediaFile>> &PlaylistManager::getMediaList() const
{
    return mediaList;
}

const Playlist& PlaylistManager::getFavouritePlaylist() const
{
    return favouritePlaylist;
}

const std::vector<Playlist> &PlaylistManager::getSavedPlaylists() const
{
    return savedPlaylists;
}

const PlayerSettings &PlaylistManager::getSettings() const
{
    return settings;
}

void PlaylistManager::updateSettings(const PlayerSettings& newSettings)
{
    settings = newSettings;
    saveConfig();
}

std::ostream &operator<<(std::ostream &os, const PlaylistManager &playlistManager)
{
    playlistManager.printLibrarySummary(os);
    os << playlistManager.settings;
    return os;
}