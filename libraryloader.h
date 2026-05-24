#ifndef LIBRARYLOADER_H
#define LIBRARYLOADER_H


#include <cstdint>

#include <QString>


struct IDiaDataSource;


class LibraryLoader
{
public:
    LibraryLoader();
    ~LibraryLoader();

    bool load();
    bool unload();

    bool isLoaded() const;

    IDiaDataSource* dataSource() const;

    QString absolutePath() const;
    QString error() const;

    QString fileName() const;
    void setFileName(const QString& newFileName);

    static QString tr(const char* sourceText, const char* disambiguation = nullptr, int n = -1);
    static QString systemMessage(uint32_t message, uint32_t language = 1024);

private:
    QString _fileName;
    QString _error;

    void* _handle;
    IDiaDataSource* _dataSource;
};


inline bool LibraryLoader::isLoaded() const
{
    return _handle != nullptr;
}

inline IDiaDataSource* LibraryLoader::dataSource() const
{
    return _dataSource;
}

inline QString LibraryLoader::error() const
{
    return _error;
}

inline QString LibraryLoader::fileName() const
{
    return _fileName;
}

inline void LibraryLoader::setFileName(const QString& fileName)
{
    _fileName = fileName;
}


#endif // LIBRARYLOADER_H
