#include "mediaExceptions.h"

#include <utility>

MediaPlayerException::MediaPlayerException(std::string errorMessage) : errorMessage(std::move(errorMessage)) {}

const char *MediaPlayerException::what() const noexcept
{
    return errorMessage.c_str();
}

FileIOException::FileIOException(const std::string &filePath, const std::string &reason) : MediaPlayerException("Eroare I/O fisier [" + filePath + "]" + reason) {}

InvalidMediaException::InvalidMediaException(const std::string &mediaIdentifier, const std::string &reason) : MediaPlayerException("Date media invalide [" + mediaIdentifier + "]" + reason) {}

DecoderException::DecoderException(const std::string &codecOrStream, const std::string &reason) : MediaPlayerException("Eroare decoder [" + codecOrStream + "]" + reason) {}