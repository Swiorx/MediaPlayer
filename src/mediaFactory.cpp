
#include "mediaFactory.h"
#include "mediaExceptions.h"

#include <algorithm>
#include <cctype>
#include <utility>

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
