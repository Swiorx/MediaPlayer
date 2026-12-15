#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <cctype>
#include <cstdint>
#include <limits>

#include "mediaFile.h"
#include "playlist.h"
#include "playerSettings.h"
#include "playlistManager.h"
#include "mediaDecoder.h"
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include "audioBook.h"

static void clearInvalidInput()
{
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static std::string cleanPath(std::string rawText)
{
    while (!rawText.empty() && std::isspace(static_cast<unsigned char>(rawText.front()))) rawText.erase(rawText.begin());
    while (!rawText.empty() && std::isspace(static_cast<unsigned char>(rawText.back()))) rawText.pop_back();
    if (rawText.size() >= 2 && ((rawText.front() == '"' && rawText.back() == '"') || (rawText.front() == '\'' && rawText.back() == '\'')))
    {
        rawText = rawText.substr(1, rawText.size() - 2);
    }
    return rawText;
}

static void printMenu()
{
    std::cout << "\n=== PulseWave Media Player ===\n";
    std::cout << "  1 Modificare setari si salvare in configFile.config\n";
    std::cout << "  2 Adaugare / redare melodii favorite\n";
    std::cout << "  3 Stergere melodie / golire playlist\n";
    std::cout << "  4 Reda fisier din biblioteca, coada sau playlist\n";
    std::cout << "  5 Adaugare melodie noua in catalog si scriere in catalog.txt\n";
    std::cout << "  6 Gestionare playlisturi si export M3U\n";
    std::cout << "  7 Sortare playlist si playAndRotate\n";
    std::cout << "  8 Filtrare fluxuri si afisare statistici\n";
    std::cout << "  9 Afisare sumar biblioteca, playlisturi si configuratie\n";
    std::cout << " 10 Rescanare folder media\n";
    std::cout << " 11 Arata optiunile\n";
    std::cout << "  0 Iesire curata din aplicatie\n";
}

static void printTrackLine(std::size_t index, const mediaFile &track)
{
    std::cout << "  [" << (index + 1) << "] " << track.getFileName() << track.getFileType() << " [" << track.getMediaCategory() << "] (" << track.getCodecName() << ", " << track.formatDuration() << ", " << track.formatFileSize() << ")\n";
}

static void printTracks(const std::vector<std::unique_ptr<mediaFile>> &tracks)
{
    if (tracks.empty())
    {
        std::cout << "  (gol)\n";
        return;
    }
    for (std::size_t index = 0; index < tracks.size(); ++index)
    {
        if (tracks[index]) printTrackLine(index, *tracks[index]);
    }
}

static void printTracks(const std::deque<std::unique_ptr<mediaFile>> &tracks)
{
    if (tracks.empty())
    {
        std::cout << "  (gol)\n";
        return;
    }
    for (std::size_t index = 0; index < tracks.size(); ++index)
    {
        if (tracks[index]) printTrackLine(index, *tracks[index]);
    }
}

static void playTrack(const mediaFile *currentTrack, const PlayerSettings &playerSettings)
{
    if (currentTrack == nullptr) return;
    currentTrack->preparePlayback(playerSettings, std::cout);
    currentTrack->printDetails(std::cout);
    if (const auto *audioBook = dynamic_cast<const AudioBook *>(currentTrack))
    {
        std::cout << "Durata medie capitol AudioBook: " << audioBook->getAverageChapterDurationSec() << "s\n";
    }

    if (currentTrack->supportsVisualPlayback() && !currentTrack->getFilePath().empty())
    {
        MediaDecoder decoder;
        if (decoder.open(currentTrack->getFilePath()))
        {
            std::cout << "Status decodor: " << decoder;
            if (decoder.hasCurrentFrame())
            {
                decoder.seekToRatio(0.1f);
                decoder.decodeNextVideoFrame();
            }
            if (decoder.isAacReady())
            {
                int16_t dummyPcm[64];
                decoder.fillAudioStreamChunk(dummyPcm, 32);
            }
        }
    }

    if (!currentTrack->getFileName().empty() && currentTrack->getFileName() != "unknown")
    {
        static_cast<void>(playerSettings.playRay(currentTrack->getFileName() + currentTrack->getFileType(), currentTrack->getCodecName(), currentTrack->getDuration(), true, currentTrack->getFilePath()));
    }
}

static Playlist *pickPlaylist(Playlist &mainPlaylist, PlaylistManager &playlistManager)
{
    const auto &savedPlaylists = playlistManager.getSavedPlaylists();
    std::cout << "  [1] " << mainPlaylist.getName() << " (Principal)\n";
    std::cout << "  [2] " << playlistManager.getFavouritePlaylist().getName() << " (Favorite)\n";
    for (std::size_t index = 0; index < savedPlaylists.size(); ++index)
    {
        std::cout << "  [" << (index + 3) << "] " << savedPlaylists[index].getName() << "\n";
    }
    std::cout << "Alegeti playlistul [1-" << (savedPlaylists.size() + 2) << "] sau 0 pentru inapoi: ";
    std::size_t selectedIndex = 0;
    if (!(std::cin >> selectedIndex))
    {
        clearInvalidInput();
        return nullptr;
    }
    if (selectedIndex == 1) return &mainPlaylist;
    if (selectedIndex == 2) return &playlistManager.getFavouritePlaylistMutable();
    if (selectedIndex >= 3 && selectedIndex <= savedPlaylists.size() + 2) return playlistManager.getSavedPlaylistMutable(selectedIndex - 3);
    return nullptr;
}

int main()
{
    const std::string configPath = "assets/configFile.config";
    const std::string catalogPath = "assets/catalog.txt";
    const std::string playlistsPath = "assets/playlists.txt";

    PlaylistManager playlistManager(configPath);
    PlayerSettings playerSettings = playlistManager.getSettings();
    Playlist mainPlaylist("Mix", true);

    try
    {
        playlistManager.loadCatalog(catalogPath, mainPlaylist);
        for (const auto &mediaItem : playlistManager.getMediaList())
        {
            if (mediaItem) mainPlaylist.addFile(mediaItem->clone());
        }
        playlistManager.loadPlaylistsFile(playlistsPath);
    }
    catch (const FileIOException &e)
    {
        std::cerr << "Eroare IO: " << e.what() << "\n";
        return 1;
    }
    catch (const InvalidMediaException &e)
    {
        std::cerr << "Eroare date media: " << e.what() << "\n";
        return 1;
    }
    catch (const MediaPlayerException &e)
    {
        std::cerr << "[Eroare MediaPlayer] " << e.what() << "\n";
        return 1;
    }

    std::cout << "Extensii media suportate: ";
    for (const auto &extension : mediaFactory::getSupportedExtensions())
    {
        std::cout << extension << " ";
    }
    std::cout << "\n";
    printMenu();

    int option = 0;
    while (true)
    {
        std::cout << "\nAlegeti optiunea dorita (0-11): ";
        if (!(std::cin >> option))
        {
            if (std::cin.eof()) break;
            clearInvalidInput();
            std::cout << "Introduceti o optiune (0-11)\n";
            continue;
        }
        if (option == 0) break;

        if (option >=1 && option <= 3)
        {
            try
            {
                if (option == 1)
                {
                    std::cout << playerSettings;
                    int newVolume = playerSettings.getVolume();
                    double newSpeed = 1.0;
                    std::string newPreset, fullscreenInput;
                    std::cout << "Introduceti volum [" << PlayerSettings::getMinVolume() << "-" << PlayerSettings::getMaxVolume() << "], viteza, preset [HD/FHD/4K], fullscreen [0/1] (ex: 80 1.0 FHD 0) sau 'back': ";
                    std::string firstToken;
                    if (!(std::cin >> firstToken) || firstToken == "back") continue;
                    try
                    {
                        newVolume = std::stoi(firstToken);
                    }
                    catch (const std::exception &e)
                    {
                        clearInvalidInput();
                        std::cout << "Date invalide, operatie anulata (" << e.what() << ")\n";
                        continue;
                    }
                    if (std::cin >> newSpeed >> newPreset >> fullscreenInput)
                    {
                        playerSettings.setVolume(newVolume);
                        playerSettings.setPlaybackSpeed(newSpeed);
                        playerSettings.applyResolutionPreset(newPreset);
                        playerSettings.setFullscreen(fullscreenInput == "1" || fullscreenInput == "d");
                        playlistManager.updateSettings(playerSettings);
                        std::cout << "Setari noi aplicate si salvate in configFile:\n" << playlistManager.getSettings();
                    }
                    else
                    {
                        clearInvalidInput();
                        std::cout << "Date invalide, operatie anulata\n";
                    }
                }
                else if (option == 2)
                {
                    std::cout << "--- Favorite ---\n";
                    const auto &favouriteTracks = playlistManager.getFavouritePlaylist().getFiles();
                    printTracks(favouriteTracks);
                    std::cout << "1 Adauga | 2 Reda | 0 Inapoi: ";
                    int subOption = 0;
                    if (!(std::cin >> subOption) || subOption == 0) { clearInvalidInput(); continue; }
                    if (subOption == 1)
                    {
                        printTracks(playlistManager.getMediaList());
                        std::cout << "Introduceti numarul melodiei [1-" << playlistManager.getMediaList().size() << "]: ";
                        std::size_t trackIndex = 0;
                        if (std::cin >> trackIndex && trackIndex >= 1 && trackIndex <= playlistManager.getMediaList().size())
                        {
                            const std::string &trackName = playlistManager.getMediaList()[trackIndex - 1]->getFileName();
                            if (playlistManager.getFavouritePlaylist().containsFile(trackName))
                            {
                                std::cout << "Piesa este deja la favorite.\n";
                            }
                            else if (playlistManager.addFavouriteByIndex(trackIndex - 1))
                            {
                                playlistManager.savePlaylistsFile(playlistsPath);
                                std::cout << "Adaugat la favorite.\n";
                            }
                        }
                        else clearInvalidInput();
                    }
                    else if (subOption == 2)
                    {
                        if (favouriteTracks.empty())
                        {
                            std::cout << "Nu exista melodii la favorite.\n";
                            continue;
                        }
                        std::cout << "Numarul piesei [1-" << favouriteTracks.size() << "], 'all' sau 'back': ";
                        std::string selection;
                        if (!(std::cin >> selection) || selection == "back") continue;
                        if (selection == "all")
                        {
                            for (const auto &track : favouriteTracks) playTrack(track.get(), playerSettings);
                        }
                        else
                        {
                            std::size_t trackIndex = std::stoul(selection);
                            if (trackIndex >= 1 && trackIndex <= favouriteTracks.size()) playTrack(favouriteTracks[trackIndex - 1].get(), playerSettings);
                        }
                    }
                }
                else if (option == 3)
                {
                    Playlist *selectedPlaylist = pickPlaylist(mainPlaylist, playlistManager);
                    if (!selectedPlaylist) continue;
                    printTracks(selectedPlaylist->getFiles());
                    if (selectedPlaylist->getFiles().empty()) continue;
                    std::cout << "Introduceti numarul melodiei de sters, 'clear' sau 'back': ";
                    std::string deleteInput;
                    if (!(std::cin >> deleteInput) || deleteInput == "back") continue;
                    if (deleteInput == "clear")
                    {
                        selectedPlaylist->clear();
                        if (selectedPlaylist != &mainPlaylist) playlistManager.savePlaylistsFile(playlistsPath);
                        std::cout << "Playlist golit.\n";
                    }
                    else
                    {
                        std::size_t trackIndex = std::stoul(deleteInput);
                        if (trackIndex >= 1 && trackIndex <= selectedPlaylist->getFiles().size())
                        {
                            bool removed = selectedPlaylist->removeFile(selectedPlaylist->getFiles()[trackIndex - 1]->getFileName());
                            if (removed && selectedPlaylist != &mainPlaylist) playlistManager.savePlaylistsFile(playlistsPath);
                            std::cout << (removed ? "Sters cu succes.\n" : "Nu a fost gasit.\n");
                        }
                    }
                }
            }
            catch (const MediaPlayerException &e)
            {
                std::cerr << "Eroare operatie: " << e.what() << "\n";
            }
            catch (const std::exception &e)
            {
                std::cerr << "Input invalid: " << e.what() << "\n";
            }
        }

        else if (option >= 4 && option <= 6)
        {
            try
            {
                if (option == 4)
                {
                    std::cout << "\nFisiere disponibile in biblioteca:\n";
                    const auto &mediaLibrary = playlistManager.getMediaList();
                    printTracks(mediaLibrary);
                    std::cout << "Introduceti numarul [1-" << mediaLibrary.size() << "], 'next', 'pl' sau 'back': ";
                    std::string choice;
                    if (!(std::cin >> choice) || choice == "back") continue;
                    if (choice == "pl")
                    {
                        Playlist *selectedPlaylist = pickPlaylist(mainPlaylist, playlistManager);
                        if (selectedPlaylist)
                        {
                            printTracks(selectedPlaylist->getFiles());
                            if (selectedPlaylist->getFiles().empty()) continue;
                            std::cout << "Numarul piesei [1-" << selectedPlaylist->getFiles().size() << "]: ";
                            std::size_t trackIndex = 0;
                            if (std::cin >> trackIndex && trackIndex >= 1 && trackIndex <= selectedPlaylist->getFiles().size())
                            {
                                playTrack(selectedPlaylist->getFiles()[trackIndex - 1].get(), playerSettings);
                            }
                            else clearInvalidInput();
                        }
                    }
                    else if (choice == "next" || choice == "0")
                    {
                        const mediaFile *currentTrack = playlistManager.playNextInQueue();
                        std::cout << "Elemente ramase in coada: " << playlistManager.getQueueCount() << "\n";
                        playTrack(currentTrack, playerSettings);
                    }
                    else
                    {
                        std::size_t trackIndex = std::stoul(choice);
                        if (trackIndex >= 1 && trackIndex <= mediaLibrary.size())
                        {
                            const mediaFile *currentTrack = playlistManager.selectTrackByIndex(trackIndex - 1);
                            std::cout << "Elemente ramase in coada: " << playlistManager.getQueueCount() << "\n";
                            playTrack(currentTrack, playerSettings);
                        }
                    }
                }
                else if (option == 5)
                {
                    std::string filePath, customName;
                    std::cout << "Introduceti calea fisierului (sau 'back'): ";
                    if (!std::getline(std::cin >> std::ws, filePath)) continue;
                    filePath = cleanPath(filePath);
                    if (filePath.empty() || filePath == "back") continue;
                    std::cout << "Nume afisat (Enter sau '-' pentru implicit): ";
                    std::getline(std::cin, customName);
                    customName = cleanPath(customName);
                    if (customName == "-") customName.clear();

                    auto newMedia = mediaFactory::createFromFile(filePath, customName);
                    if (!newMedia) continue;
                    newMedia->printDetails(std::cout);
                    if (const mediaFile *firstTrack = mainPlaylist.getFrontFile())
                    {
                        std::cout << "Comparatie cu primul element (" << firstTrack->getFileName() << "): Egal=" << (*newMedia == *firstTrack) << ", Mai mic=" << (*newMedia < *firstTrack) << "\n";
                    }
                    newMedia->writeToCatalog(catalogPath);
                    mainPlaylist.addFile(newMedia->clone());
                    mainPlaylist.addFilePlayNext(newMedia->clone());
                    playlistManager.addMediaToLibrary(std::move(newMedia));
                    std::cout << "Melodie adaugata si salvata in " << catalogPath << "\n";
                }
                else if (option == 6)
                {
                    const auto &savedPlaylists = playlistManager.getSavedPlaylists();
                    std::cout << "\n--- Playlisturi ---\n";
                    std::cout << "  - " << mainPlaylist.getName() << " (" << mainPlaylist.getFileCount() << " piese)\n";
                    std::cout << "  - " << playlistManager.getFavouritePlaylist().getName() << " (" << playlistManager.getFavouritePlaylist().getFileCount() << " piese)\n";
                    for (const auto &savedPlaylist : savedPlaylists) std::cout << "  - " << savedPlaylist.getName() << " (" << savedPlaylist.getFileCount() << " piese)\n";

                    std::cout << "1 Creare | 2 Adauga piese | 3 Export M3U | 4 Sterge | 0 Inapoi: ";
                    int subOption = 0;
                    if (!(std::cin >> subOption) || subOption == 0) { clearInvalidInput(); continue; }
                    if (subOption == 1)
                    {
                        std::string playlistName, trackSelection;
                        std::cout << "Nume playlist: ";
                        if (!std::getline(std::cin >> std::ws, playlistName)) continue;
                        playlistName = cleanPath(playlistName);
                        Playlist newPlaylist(playlistName, false);
                        printTracks(playlistManager.getMediaList());
                        std::cout << "Indecsi (ex: 1 2), 'all' sau 'find <cuvant>': ";
                        if (std::getline(std::cin >> std::ws, trackSelection))
                        {
                            trackSelection = cleanPath(trackSelection);
                            if (trackSelection == "all")
                            {
                                for (const auto &track : playlistManager.getMediaList()) if (track) newPlaylist.addFile(track->clone());
                            }
                            else if (trackSelection.rfind("find ", 0) == 0)
                            {
                                Playlist foundPlaylist = mainPlaylist.searchByName(cleanPath(trackSelection.substr(5)));
                                for (const auto &track : foundPlaylist.getFiles()) if (track) newPlaylist.addFile(track->clone());
                            }
                            else
                            {
                                std::istringstream selectionStream(trackSelection);
                                std::size_t trackIndex = 0;
                                while (selectionStream >> trackIndex) if (trackIndex >= 1 && trackIndex <= playlistManager.getMediaList().size()) newPlaylist.addFile(playlistManager.getMediaList()[trackIndex - 1]->clone());
                            }
                        }
                        newPlaylist.exportToM3U(playlistName + ".m3u");
                        std::cout << "Playlist creat (" << newPlaylist.getFileCount() << " piese, " << newPlaylist.getTotalFileSizeKB() << " KB) si exportat in " << playlistName << ".m3u\n";
                        playlistManager.addSavedPlaylist(std::move(newPlaylist));
                        playlistManager.savePlaylistsFile(playlistsPath);
                    }
                    else if (subOption == 3)
                    {
                        const Playlist *selectedPlaylist = pickPlaylist(mainPlaylist, playlistManager);
                        if (selectedPlaylist)
                        {
                            selectedPlaylist->exportToM3U(selectedPlaylist->getName() + ".m3u");
                            std::cout << "Exportat in " << selectedPlaylist->getName() << ".m3u\n";
                        }
                    }
                    else if (subOption == 2 || subOption == 4)
                    {
                        if (savedPlaylists.empty())
                        {
                            std::cout << "Nu exista playlisturi salvate. Creeaza unul cu optiunea 1.\n";
                            continue;
                        }
                        for (std::size_t index = 0; index < savedPlaylists.size(); ++index) std::cout << "  [" << (index + 1) << "] " << savedPlaylists[index].getName() << "\n";
                        std::cout << "Alegeti playlistul [1-" << savedPlaylists.size() << "]: ";
                        std::size_t playlistIndex = 0;
                        if (!(std::cin >> playlistIndex) || playlistIndex < 1 || playlistIndex > savedPlaylists.size())
                        {
                            clearInvalidInput();
                            continue;
                        }
                        if (subOption == 2)
                        {
                            printTracks(playlistManager.getMediaList());
                            std::cout << "Numarul piesei de adaugat: ";
                            std::size_t mediaIndex = 0;
                            if (std::cin >> mediaIndex && mediaIndex >= 1 && mediaIndex <= playlistManager.getMediaList().size())
                            {
                                playlistManager.addTrackToSavedPlaylist(playlistIndex - 1, mediaIndex - 1);
                                playlistManager.savePlaylistsFile(playlistsPath);
                                std::cout << "Piesa adaugata in playlist.\n";
                            }
                            else clearInvalidInput();
                        }
                        else if (playlistManager.removeSavedPlaylist(playlistIndex - 1))
                        {
                            playlistManager.savePlaylistsFile(playlistsPath);
                            std::cout << "Playlist sters.\n";
                        }
                    }
                }
            }
            catch (const MediaPlayerException &e)
            {
                std::cerr << "Eroare operatie: " << e.what() << "\n";
            }
            catch (const std::exception &e)
            {
                std::cerr << "Input invalid: " << e.what() << "\n";
            }
        }
        else
        {
            try
            {
                if (option == 7)
                {
                    Playlist *selectedPlaylist = pickPlaylist(mainPlaylist, playlistManager);
                    if (!selectedPlaylist) continue;
                    if (selectedPlaylist->getFileCount() == 0)
                    {
                        std::cout << "Playlistul ales este gol.\n";
                        continue;
                    }
                    std::cout << "Playlist curent: " << selectedPlaylist->getName() << " (" << selectedPlaylist->getFileCount() << " piese), Repeat=" << selectedPlaylist->isRepeatAll() << "\n";
                    selectedPlaylist->toggleRepeatAll();
                    selectedPlaylist->sortByDuration(false);
                    selectedPlaylist->playAndRotate(playerSettings, std::cout);
                    if (selectedPlaylist != &mainPlaylist) playlistManager.savePlaylistsFile(playlistsPath);
                    std::cout << "Stare playlist dupa sortare si rotire:\n" << *selectedPlaylist << "\n";
                }
                else if (option == 8)
                {
                    const Playlist *selectedPlaylist = pickPlaylist(mainPlaylist, playlistManager);
                    if (!selectedPlaylist) continue;
                    Playlist audioPlaylist = selectedPlaylist->filterAudioOnly();
                    Playlist videoPlaylist = selectedPlaylist->filterVideosOnly();
                    std::cout << "Fisiere Audio: " << audioPlaylist.getFileCount() << " (Durata totala: " << audioPlaylist.getTotalDuration() << "s)\n";
                    std::cout << "Fisiere Video: " << videoPlaylist.getFileCount() << " (Durata totala: " << videoPlaylist.getTotalDuration() << "s)\n";
                    selectedPlaylist->analyzePlaylist(std::cout);
                }
                else if (option == 9)
                {
                    playlistManager.updateFolderPath(playlistManager.getFolderPath());
                    for (const auto &mediaItem : playlistManager.getMediaList()) if (mediaItem) mainPlaylist.addFile(mediaItem->clone());
                    std::cout << playlistManager << "\n--- Playlist Principal ---\n" << mainPlaylist << "\n";
                    for (const auto &savedPlaylist : playlistManager.getSavedPlaylists()) std::cout << savedPlaylist << "\n";
                }
                else if (option == 10)
                {
                    playlistManager.updateMediaList();
                    for (const auto &mediaItem : playlistManager.getMediaList()) if (mediaItem) mainPlaylist.addFile(mediaItem->clone());
                    std::cout << "Folder " << playlistManager.getFolderPath() << " rescanat. Fisiere gasite:\n";
                    printTracks(playlistManager.getMediaList());
                }
                else if (option == 11)
                {
                    printMenu();
                }
                else
                {
                    std::cout << "Optiune nerecunoscuta: " << option << "\n";
                }
            }
            catch (const MediaPlayerException &e)
            {
                std::cerr << "Eroare operatie: " << e.what() << "\n";
            }
            catch (const std::exception &e)
            {
                std::cerr << "Input invalid: " << e.what() << "\n";
            }
        }
    }

    return 0;
}