#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "mediaFile.h"
#include "playlist.h"
#include "playerSettings.h"
#include "playlistManager.h"
#include "mediaDecoder.h"
#include "mediaExceptions.h"
#include "mediaFactory.h"
#include <cstdint>
#include <limits>
#include <typeinfo>

#include "audioBook.h"

static void clearInvalidInput()
{
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

int main()
{
        const std::string configPath = "assets/configFile.config";
        const std::string catalogPath = "assets/catalog.txt";
        const std::string playlistsPath = "assets/playlists.txt";
        
        PlaylistManager playlistManager(configPath);
        PlayerSettings setari = playlistManager.getSettings();
        
        Playlist playlistPrincipal("Mix", true);
        try
        {
            playlistManager.loadCatalog(catalogPath, playlistPrincipal);
            playlistManager.loadPlaylistsFile(playlistsPath);
        }
        catch (const FileIOException &e)
        {
            std::cerr << "Eroare IO" << e.what() << "\n";
            return 1;
        }
        catch (const InvalidMediaException &e)
        {
            std::cerr << "Eroare date media " << e.what() << "\n";
            return 1;
        }
        catch (const MediaPlayerException &e)
        {
            std::cerr << "[Eroare MediaPlayer] " << e.what() << "\n";
            return 1;
        }
        std::cout << "Extensii media suportate: ";
        for (const auto &ext : mediaFactory::getSupportedExtensions())
        {
            std::cout << ext << " ";
        }
        std::cout<< "\n";
        
        std::cout << "  1 Modificare setari si salvare in configFile.config\n";
        std::cout << "  2 Adaugare melodie la favorite\n";
        std::cout << "  3 Stergere melodie din playlist / favorite\n";
        std::cout << "  4 Reda fisier din biblioteca sau coada\n";
        std::cout << "  5 Adaugare melodie noua in catalog si scriere in catalog.txt\n";
        std::cout << "  6 Creare playlist nou din melodii si export M3U\n";
        std::cout << "  7 Sortare playlist si playAndRotate\n";
        std::cout << "  8 Filtrare fluxuri si afisare statistici\n";
        std::cout << "  9 Afisare sumar biblioteca, playlisturi si configuratie\n";
        std::cout << " 10 Rescanare folder media\n";
        std::cout << " 11 Arata optiunile\n";
        std::cout << "  0 Iesire curata din aplicatie\n";


        int optiune = 0;
        while (true)
        {
            std::cout << "\nAlegeti optiunea dorita (0-11): ";
            if (!(std::cin >> optiune))
            {
                if (std::cin.eof()) break;

                clearInvalidInput();
                std::cout<< "Introduceti optiun (0-11)" << "\n";
                continue;
            }
            if (optiune == 0) break;

            try
            {
                if (optiune == 1)
                {
                    int deltaVol = 5;
                    double vitezaNoua = 1.0;
                    std::string presetNou;
                    std::string firstToken;
                    std::cout << "Introduceti deltaVol" << "nivel permis: " << PlayerSettings::getMinVolume() << "-" << PlayerSettings::getMaxVolume() << ", vitezaNoua, presetNou (ex: 5 1.0 HD) sau 'back': ";
                    if (!(std::cin >> firstToken) || firstToken == "back") continue;
                    try
                    {
                        deltaVol = std::stoi(firstToken);
                    }
                    catch (const std::exception &e)
                    {
                        clearInvalidInput();
                        std::cout << std::string("Date invalide, operatie anulata ") + e.what() << "\n";
                        continue;
                    }
                    if (std::cin >> deltaVol >> vitezaNoua >> presetNou)
                    {
                        setari.applyAudioVisualProfile(deltaVol, vitezaNoua, presetNou, false);
                        playlistManager.updateSettings(setari);
                        std::cout << "Setari noi aplicate si salvate in configFile: " << playlistManager.getSettings();
                    }
                    else
                    {
                        clearInvalidInput();
                        std::cout << "Date invalide, operatie anulata" << "\n";
                    }
                }
                else if (optiune == 2)
                {
                    std::string numeFav;
                    std::cout << "Introduceti numele melodiei pentru favorite sau 'back': ";
                    if (std::cin >> numeFav && numeFav != "back")
                    {
                        playlistManager.addFavouriteByName(numeFav);
                        std::cout << "Adaugat la favorite. Playlist favorite curent:\n" << playlistManager.getFavouritePlaylist() << "\n";
                    }
                }
                else if (optiune == 3)
                {
                    std::string numeStergere;
                    std::cout << "Introduceti numele melodiei de sters sau 'back': ";
                    if (std::cin >> numeStergere && numeStergere != "back")
                    {
                        const bool contained = playlistPrincipal.containsFile(numeStergere);
                        const bool sters = playlistPrincipal.removeFile(numeStergere);
                        const bool stersFav = playlistManager.removeFavouriteByName(numeStergere);
                        std::cout << "Verificare existenta ('" << numeStergere << "'): " << (contained ? "Gasit" : "Nu exista") << "\n";
                        std::cout << "Stergere fisier '" << numeStergere << "': "
                                  << ((sters || stersFav) ? "Succes" : "Nu a fost gasit") << "\n";
                    }
                }
                else if (optiune == 4)
                {
                    std::cout << "\nFisiere disponibile in biblioteca:\n";
                    const auto &lib = playlistManager.getMediaList();
                    for (size_t idx = 0; idx < lib.size(); ++idx)
                    {
                        std::cout << "  [" << (idx + 1) << "] " << lib[idx]->getFileName() << lib[idx]->getFileType()
                                  << " (" << lib[idx]->getCodecName() << ")\n";
                    }
                    std::cout << "Introduceti numarul [1-" << lib.size() << "], 'back' sau 'next': ";
                    std::string alegere;
                    const mediaFile *current = nullptr;
                    if (std::cin >> alegere)
                    {
                        if (alegere == "back") continue;
                        if (alegere == "next" || alegere == "0")
                        {
                            current = playlistManager.playNextInQueue();
                        }
                        else
                        {
                            for (size_t idx = 0; idx < lib.size(); ++idx)
                            {
                                if (alegere == std::to_string(idx + 1))
                                {
                                    current = playlistManager.selectTrackByIndex(idx);
                                    break;
                                }
                            }
                        }
                    }

                    if (current != nullptr)
                    {
                        current->printDetails(std::cout);
                        try
                        {
                            const auto &book = dynamic_cast<const AudioBook &>(*current);
                            std::cout << "Durata medie capitol AudioBook: " << book.getAverageChapterDurationSec() << "s\n";
                        }
                        catch (const std::bad_cast &e)
                        {
                            std::cout << "Info tip media (" << e.what() << ") nu este AudioBook\n";
                        }
                        std::cout << "Elemente ramase in coada: " << playlistManager.getQueueCount() << "\n";

                        if (current->supportsVisualPlayback() && !current->getFilePath().empty())
                        {
                            MediaDecoder decoder;
                            if (decoder.open(current->getFilePath()))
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

                        if (!current->getFileName().empty() && current->getFileName() != "unknown")
                        {
                            setari.playRay(current->getFileName() + current->getFileType(), current->getCodecName(), current->getDuration(), true, current->getFilePath());
                        }
                    }
                }

                else if (optiune == 5)
                {
                    std::string nume, cale, tip;
                    int durata = 0;
                    int marime = 0;
                    std::cout << "Introduceti nume cale tip durata marime (ex: melodie ./media/piesa.mp3 .mp3 180 5000) sau 'back': ";
                    if (!(std::cin >> nume) || nume == "back") continue;
                    if (std::cin >> cale >> tip >> durata >> marime)
                    {
                        auto mediaNoua = mediaFactory::createFromExtension(nume,cale,tip,durata,marime);
                        if (!mediaNoua) continue;
                        mediaNoua->scanMedia();
                        mediaNoua->printDetails(std::cout);

                        if (const mediaFile *first = playlistPrincipal.getFrontFile())
                        {
                            std::cout << "Comparatie cu primul element (" << first->getFileName() << "): " << "Egal= " << (*mediaNoua == *first) << ", Mai mic=" << (*mediaNoua < *first) << "\n";
                        }

                        mediaNoua->writeToCatalog(catalogPath);
                        playlistPrincipal.addFile(mediaNoua->clone());
                        playlistPrincipal.addFilePlayNext(mediaNoua->clone());
                        playlistManager.addMediaToLibrary(std::move(mediaNoua));

                        std::cout << "Melodie adaugata si salvata in " << catalogPath  << "\n";
                    }
                }
                else if (optiune == 6)
                {
                    std::string numePlaylist, keyword;
                    std::cout << "Introduceti numePlaylist keyword (ex: PlaylistRock rock) sau 'back': ";
                    if (!(std::cin >> numePlaylist) || numePlaylist == "back") continue;
                    if (std::cin >> keyword)
                    {
                        Playlist playlistNou = playlistPrincipal.searchByName(keyword);
                        std::string m3uPath = numePlaylist + ".m3u";
                        playlistNou.exportToM3U(m3uPath);
                        std::cout << "Playlist '" << playlistNou.getName() << "' creat cu " << playlistNou.getFileCount()
                                  << " melodii (" << playlistNou.getTotalFileSizeKB() << " KB), Repeat=" << playlistNou.isRepeatAll() << ".\n";
                        std::cout << playlistNou << "\n";
                    }
                }
                else if (optiune == 7)
                {
                    std::cout << "Playlist curent: " << playlistPrincipal.getName() << " (" << playlistPrincipal.getFiles().size()
                              << " piese), Repeat=" << playlistPrincipal.isRepeatAll() << "\n";
                    playlistPrincipal.toggleRepeatAll();
                    playlistPrincipal.sortByDuration(false);
                    playlistPrincipal.playAndRotate(setari, std::cout);
                    std::cout << "Stare playlist dupa sortare si rotire:\n" << playlistPrincipal << "\n";
                }
                else if (optiune == 8)
                {
                    Playlist audioPl = playlistPrincipal.filterAudioOnly();
                    Playlist videoPl = playlistPrincipal.filterVideosOnly();
                    std::cout << "Fisiere Audio: " << audioPl.getFileCount() << " (Durata totala: " << audioPl.getTotalDuration() << "s)\n";
                    std::cout << "Fisiere Video: " << videoPl.getFileCount() << " (Durata totala: " << videoPl.getTotalDuration() << "s)\n";
                    playlistPrincipal.analyzePlaylist(std::cout);
                }
                else if (optiune == 9)
                {
                    playlistManager.updateFolderPath(playlistManager.getFolderPath());
                    std::cout << "Config Path: " << configPath << " | Folder Scanat: " << playlistManager.getFolderPath() << "\n";
                    std::cout << "Setari curente: " << playlistManager.getSettings();
                    std::cout << "Durata efectiva a bibliotecii: " << playlistManager.getEffectiveLibraryDuration()
                              << "s | Spatiu total: " << playlistManager.getLibraryTotalSizeKB()
                              << " KB | Coada: " << playlistManager.getQueueCount() << "\n";
                    playlistManager.printLibrarySummary(std::cout);
                    for (const auto &pl : playlistManager.getSavedPlaylists()) std::cout << pl << "\n";
                }
                else if (optiune == 10)
                {
                    playlistManager.updateMediaList();
                    std::cout << "Folder " << playlistManager.getFolderPath() << " rescanat. Fisiere gasite: " << "\n";
                    const auto &media = playlistManager.getMediaList();
                    for (size_t idx = 0; idx < media.size(); idx++)
                    {
                        std::cout<< " (" << idx + 1 << ") " << media[idx]->getFileName() << media[idx]->getFileType() << "\n";
                    }
                }
                else if (optiune == 11)
                {
                    std::cout << "  1 Modificare setari si salvare in configFile.config\n";
                    std::cout << "  2 Adaugare melodie la favorite\n";
                    std::cout << "  3 Stergere melodie din playlist / favorite\n";
                    std::cout << "  4 Reda fisier din biblioteca sau coada\n";
                    std::cout << "  5 Adaugare melodie noua in catalog si scriere in catalog.txt\n";
                    std::cout << "  6 Creare playlist nou din melodii si export M3U\n";
                    std::cout << "  7 Sortare playlist si playAndRotate\n";
                    std::cout << "  8 Filtrare fluxuri si afisare statistici\n";
                    std::cout << "  9 Afisare sumar biblioteca, playlisturi si configuratie\n";
                    std::cout << " 10 Rescanare folder media\n";
                    std::cout << " 11 Arata optiunile\n";
                    std::cout << "  0 Iesire curata din aplicatie\n";
                }
                else
                {
                    std::cout << "Optiune nerecunoscuta: " << optiune << "\n";
                }
            }
            catch (const MediaPlayerException &e)
            {
                std::cerr << "Eroare operatie " << e.what() << "\n";
            }
        }

    return 0;
}
