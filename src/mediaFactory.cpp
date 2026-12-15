
#include "mediaFactory.h"
#include "mediaDecoder.h"
#include "mediaExceptions.h"

#include <algorithm>
#include <cctype>
#include <utility>
#include <cstdint>
#include <filesystem>
#include <fstream>

#include <mkvparser/mkvparser.h>
#include <mkvparser/mkvreader.h>
#include <minimp4.h>
#include <raylib.h>

namespace
{
    int probeDurationSeconds(const std::string &filePath, const std::string &extension, int fileSize)
    {
        if (extension == ".mp4" || extension == ".m4b")
        {
            std::ifstream inFile(std::filesystem::path(filePath), std::ios::binary | std::ios::ate);
            if (inFile.is_open())
            {
                const std::streamsize fSize = inFile.tellg();
                inFile.seekg(0, std::ios::beg);
                if (fSize > 16)
                {
                    mp4MemoryBuffer mp4Buf{&inFile, static_cast<int64_t>(fSize)};
                    MP4D_demux_t mp4{};
                    if (MP4D_open(&mp4, minimp4Read, &mp4Buf, mp4Buf.size))
                    {
                        int durSec = 0;
                        if (mp4.timescale > 0)
                        {
                            const uint64_t totalTicks = (static_cast<uint64_t>(mp4.duration_hi) << 32) | static_cast<uint64_t>(mp4.duration_lo);
                            durSec = static_cast<int>(totalTicks / mp4.timescale);
                        }
                        MP4D_close(&mp4);
                        if (durSec > 0)
                        {
                            return durSec;
                        }
                    }
                }
            }
        }
        else if (extension == ".mkv")
        {
            mkvparser::MkvReader reader;
            if (reader.Open(filePath.c_str()) == 0)
            {
                long long pos = 0;
                mkvparser::Segment *pSegment = nullptr;
                if (mkvparser::Segment::CreateInstance(&reader, pos, pSegment) == 0 && pSegment != nullptr)
                {
                    int durSec = 0;
                    if (pSegment->Load() >= 0 && pSegment->GetInfo() != nullptr)
                    {
                        const long long durNs = pSegment->GetInfo()->GetDuration();
                        if (durNs > 0)
                        {
                            durSec = static_cast<int>(durNs / 1000000000LL);
                        }
                    }
                    delete pSegment;
                    if (durSec > 0)
                    {
                        return durSec;
                    }
                }
            }
        }
        else if (extension == ".wav" || extension == ".ogg" || extension == ".mp3" || extension == ".qoa")
        {
            SetTraceLogLevel(LOG_WARNING);
            Wave wave = LoadWave(filePath.c_str());
            if (wave.frameCount > 0 && wave.sampleRate > 0)
            {
                const int durSec = static_cast<int>(wave.frameCount / wave.sampleRate);
                UnloadWave(wave);
                if (durSec > 0)
                {
                    return durSec;
                }
            }
            else if (wave.data != nullptr)
            {
                UnloadWave(wave);
            }

        }

        const int fallback = (extension == ".mp4" || extension == ".mkv") ? (fileSize / 16 + 30) : (fileSize / 8 + 60);
        return std::max(1, fallback);
    }
}

std::unordered_map<std::string, mediaFactory::CreatorFn>& mediaFactory::getRegistry()
{
    static std::unordered_map<std::string, CreatorFn> registry;
    return registry;
}

std::string mediaFactory::normalizeExtension(const std::string& ext)
{
    std::string normalized = ext;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return normalized;
}

bool mediaFactory::registerType(const std::vector<std::string>& extensions, const CreatorFn &creator)
{
    auto &registry = getRegistry();
    for (const auto &ext : extensions)
    {
        registry[normalizeExtension(ext)] = creator;
    }
    return true;
}

std::unique_ptr<mediaFile> mediaFactory::createFromExtension(const std::string& fileName, const std::string& filePath, const std::string& fileType, int durationVal, int fileSizeVal)
{
    const std::string key = normalizeExtension(fileType);
    const auto &registry = getRegistry();
    const auto it = registry.find(key);
    if (it == registry.end()) throw InvalidMediaException(fileName, "Extensie media nesuportata: " + fileType);
    return it->second(fileName, filePath, key, durationVal, fileSizeVal);
}

std::unique_ptr<mediaFile> mediaFactory::createFromFile(const std::string &filePath, const std::string &customName)
{
    const std::filesystem::path fsPath(filePath);
    if (!std::filesystem::exists(fsPath) || !std::filesystem::is_regular_file(fsPath))
    {
        throw FileIOException(filePath, "Fisierul media nu exista pe disc.");
    }

    const std::string ext = normalizeExtension(fsPath.extension().string());
    if (!isExtensionSupported(ext))
    {
        throw InvalidMediaException(fsPath.filename().string(), "Extensie media nesuportata: " + ext);
    }

    const std::string name = customName.empty() ? fsPath.stem().string() : customName;
    int sizeKB = static_cast<int>(std::filesystem::file_size(fsPath) / 1024);
    if (sizeKB <= 0)
    {
        sizeKB = 1;
    }

    const int durationSec = probeDurationSeconds(fsPath.string(), ext, sizeKB);
    auto media = createFromExtension(name, fsPath.string(), ext, durationSec, sizeKB);
    if (media)
    {
        media->scanMedia();
    }
    return media;
}

bool mediaFactory::isExtensionSupported(const std::string& extension)
{
    const auto &registry = getRegistry();
    return registry.find(normalizeExtension(extension)) != registry.end();
}

std::vector<std::string> mediaFactory::getSupportedExtensions()
{
    const auto &registry = getRegistry();
    std::vector<std::string> extensions;
    extensions.reserve(registry.size());
    for (const auto &entry : registry)
    {
        extensions.push_back(entry.first);
    }
    std::sort(extensions.begin(), extensions.end());
    return extensions;
}
