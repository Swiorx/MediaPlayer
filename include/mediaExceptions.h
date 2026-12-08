#ifndef OOP_MEDIAEXCEPTIONS_H
#define OOP_MEDIAEXCEPTIONS_H

#include <exception>
#include <string>

class MediaPlayerException : public std::exception
{
private:
    std::string errorMessage;

public:
    explicit MediaPlayerException(std::string errorMessage);
    const char *what() const noexcept override;
};

class FileIOException : public MediaPlayerException
{
public:
    FileIOException(const std::string &filePath, const std::string &reason);
};

class InvalidMediaException : public MediaPlayerException
{
public:
    InvalidMediaException(const std::string &mediaIdentifier, const std::string &reason);
};

class DecoderException : public MediaPlayerException
{
public:
    DecoderException(const std::string &codecOrStream, const std::string &reason);
};

#endif //OOP_MEDIAEXCEPTIONS_H