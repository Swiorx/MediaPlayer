
#ifndef OOP_MEDIAFACTORY_H
#define OOP_MEDIAFACTORY_H

#include "mediaFile.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class mediaFactory
{
public:
    using CreatorFn = std::function<std::unique_ptr<mediaFile>( const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal)>;

private:
    static std::unordered_map<std::string, CreatorFn> &getRegistry();
    static std::string normalizeExtension(const std::string &ext);

public:
    static bool registerType(const std::vector<std::string> &extensions, const CreatorFn &creator);
    static std::unique_ptr<mediaFile> createFromExtension(const std::string &fileName, const std::string &filePath, const std::string &fileType, int durationVal, int fileSizeVal);
    static bool isExtensionSupported(const std::string &extension);
    static std::vector<std::string> getSupportedExtensions();
    static std::unique_ptr<mediaFile> createFromFile(const std::string &filePath, const std::string &customName = "");
};



#endif //OOP_MEDIAFACTORY_H