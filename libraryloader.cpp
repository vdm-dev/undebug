#include "libraryloader.h"

#include <QCoreApplication>
#include <QFileInfo>

#define WIN32_LEAN_AND_MEAN
#include <dia2.h>


LibraryLoader::LibraryLoader()
    : _handle(nullptr)
    , _dataSource(nullptr)
{
}

LibraryLoader::~LibraryLoader()
{
    unload();
}

bool LibraryLoader::load()
{
    if (_handle)
    {
        _error = systemMessage(ERROR_ACCESS_DENIED);
        return false;
    }

    if (_fileName.isEmpty())
    {
        _error = systemMessage(ERROR_INVALID_NAME);
        return false;
    }

    auto fileName = _fileName.toStdWString();

    auto handle = ::LoadLibraryW(fileName.c_str());
    if (!handle)
    {
        _error = systemMessage(::GetLastError());
        return false;
    }

    HRESULT (WINAPI *GetClassObject)(REFCLSID rclsid, REFIID riid, LPVOID* ppv);

    *((FARPROC*) &GetClassObject) = ::GetProcAddress(handle, "DllGetClassObject");
    if (!GetClassObject)
    {
        _error = systemMessage(::GetLastError());
        ::FreeLibrary(handle);
        return false;
    }

    IClassFactory* factory = nullptr;
    HRESULT result = GetClassObject(__uuidof(DiaSource), IID_IClassFactory, (LPVOID*) &factory);
    if (FAILED(result))
    {
        _error = systemMessage(result);
        ::FreeLibrary(handle);
        return false;
    }

    IDiaDataSource* dataSource;
    result = factory->CreateInstance(nullptr, __uuidof(IDiaDataSource), (void**) &dataSource);
    factory->Release();
    if (FAILED(result))
    {
        _error = systemMessage(result);
        ::FreeLibrary(handle);
        return false;
    }

    _dataSource = dataSource;
    _handle = handle;
    return true;
}

bool LibraryLoader::unload()
{
    if (!_handle)
    {
        _error = systemMessage(ERROR_ACCESS_DENIED);
        return false;
    }

    if (_dataSource)
    {
        _dataSource->Release();
        _dataSource = nullptr;
    }

    if (!::FreeLibrary(reinterpret_cast<HMODULE>(_handle)))
    {
        _error = systemMessage(::GetLastError());
        return false;
    }

    _handle = nullptr;
    return true;
}

QString LibraryLoader::absolutePath() const
{
    if (!_handle)
        return QString();

    auto handle = reinterpret_cast<HMODULE>(_handle);
    std::vector<wchar_t> buffer(MAX_PATH + 1);

    while (true)
    {
        ::GetModuleFileNameW(handle, buffer.data(), buffer.size() - 1);

        auto code = ::GetLastError();
        if (code == ERROR_INSUFFICIENT_BUFFER)
        {
            buffer.resize(buffer.size() + MAX_PATH);
        }
        else
        {
            break;
        }
    }

    return QString::fromWCharArray(buffer.data());
}

QString LibraryLoader::tr(const char* sourceText, const char* disambiguation, int n)
{
    return QCoreApplication::translate("LibraryLoader", sourceText, disambiguation, n);
}

QString LibraryLoader::systemMessage(uint32_t message, uint32_t language)
{
    wchar_t* buffer = nullptr;

    auto size = ::FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
        nullptr,
        message,
        language,
        reinterpret_cast<wchar_t*>(&buffer),
        0,
        nullptr);

    if (size < 1)
    {
        uint32_t code = ::GetLastError();
        return tr("Format message failed with 0x%1").arg(code, 0, 16);
    }

    auto result = QString::fromWCharArray(buffer, size);

    ::LocalFree(buffer);

    return result;
}
