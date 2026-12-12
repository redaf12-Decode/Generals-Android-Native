/*
** Win32 names the game engine still uses, mapped onto POSIX on Android.
**
** The engine was written against Win32.  The renderer and device are ported
** separately; this header keeps the remaining game-engine code compiling by
** providing the Win32 scalar types and the few shell/file helpers it calls.
** The helpers are intentionally small and deterministic: they exist to let the
** non-renderer engine build and run its simulation, not to emulate Windows.
*/

#pragma once

#ifndef PLATFORM_WIN32COMPAT_H
#define PLATFORM_WIN32COMPAT_H

#if !defined(_WIN32)

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wctype.h>
#include <wchar.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <filesystem>
#include <system_error>
#include <signal.h>

#ifndef WINAPI
#define WINAPI
#endif
#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef FAR
#define FAR
#endif
#ifndef NEAR
#define NEAR
#endif

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef __max
#define __max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef __min
#define __min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#ifndef __int64
#define __int64 long long
#endif
#ifndef _int64
#define _int64 long long
#endif

typedef uint32_t DWORD;
typedef uint32_t ULONG;
typedef int32_t LONG;
typedef int32_t HRESULT;
typedef int32_t INT;
typedef unsigned int UINT;
typedef int BOOL;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned short USHORT;
typedef uintptr_t DWORD_PTR;
typedef uintptr_t UINT_PTR;
typedef intptr_t INT_PTR;
typedef int64_t LONGLONG;
typedef uint64_t ULONGLONG;

typedef void* HANDLE;
typedef void* HWND;
typedef void* HINSTANCE;
typedef void* HMODULE;
typedef void* LPVOID;
typedef const void* LPCVOID;
typedef void* PVOID;
typedef char* LPSTR;
typedef const char* LPCSTR;
typedef wchar_t* LPWSTR;
typedef const wchar_t* LPCWSTR;
typedef wchar_t* PWSTR;
typedef const wchar_t* PCWSTR;
typedef uint32_t COLORREF;
typedef uint32_t LCID;
typedef uint32_t ACCESS_MASK;

typedef struct _GUID
{
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID IID;
typedef GUID CLSID;
typedef const GUID& REFGUID;
typedef const IID& REFIID;
typedef const CLSID& REFCLSID;

typedef struct _FILETIME
{
    uint32_t dwLowDateTime;
    uint32_t dwHighDateTime;
} FILETIME;

typedef struct _SYSTEMTIME
{
    uint16_t wYear;
    uint16_t wMonth;
    uint16_t wDayOfWeek;
    uint16_t wDay;
    uint16_t wHour;
    uint16_t wMinute;
    uint16_t wSecond;
    uint16_t wMilliseconds;
} SYSTEMTIME;

inline int _stricmp(const char* a, const char* b) { return strcasecmp(a, b); }
inline int _strnicmp(const char* a, const char* b, size_t n) { return strncasecmp(a, b, n); }
inline int _wcsicmp(const wchar_t* a, const wchar_t* b) { return wcscasecmp(a, b); }
inline int _wcsnicmp(const wchar_t* a, const wchar_t* b, size_t n) { return wcsncasecmp(a, b, n); }

inline UINT GetDoubleClickTime() { return 500; }

inline BOOL CreateDirectory(const char* path, void*)
{
    return ::mkdir(path, 0755) == 0 || errno == EEXIST;
}
inline BOOL CreateDirectoryA(const char* path, void* security) { return CreateDirectory(path, security); }

inline DWORD GetModuleFileName(HMODULE, char* buffer, DWORD size)
{
    if (buffer != nullptr && size != 0)
        buffer[0] = 0;
    return 0;
}
inline DWORD GetModuleFileNameA(HMODULE module, char* buffer, DWORD size)
{
    return GetModuleFileName(module, buffer, size);
}

inline BOOL CopyFile(const char* source, const char* destination, BOOL failIfExists)
{
    std::error_code error;
    const auto options = failIfExists
        ? std::filesystem::copy_options::none
        : std::filesystem::copy_options::overwrite_existing;
    return std::filesystem::copy_file(source, destination, options, error) ? TRUE : FALSE;
}
inline BOOL CopyFileA(const char* source, const char* destination, BOOL failIfExists)
{
    return CopyFile(source, destination, failIfExists);
}

inline BOOL SetWindowText(HWND, const char*) { return TRUE; }
inline BOOL SetWindowTextW(HWND, const wchar_t*) { return TRUE; }
inline HMODULE GetModuleHandleA(const char*) { return nullptr; }
inline void CoTaskMemFree(void* memory) { free(memory); }

struct CComModule
{
    HINSTANCE m_hInst = nullptr;
    template <typename... Args> void Init(Args...) {}
    void Term() {}
};

static const GUID FOLDERID_Documents = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};
static const int CSIDL_PERSONAL = 5;
static const DWORD KF_FLAG_DEFAULT = 0;

typedef HRESULT (WINAPI* PFN_SHGetKnownFolderPath)(const GUID&, DWORD, HANDLE, PWSTR*);

inline HRESULT SHGetKnownFolderPath(const GUID&, DWORD, HANDLE, PWSTR* out)
{
    if (out == nullptr)
        return -1;
    const char* directory = getenv("ZH_USER_DATA_DIR");
    if (directory == nullptr)
        directory = "/storage/emulated/0/Android/data/com.generalsx.android/files/Generals";
    const size_t length = strlen(directory) + 1;
    wchar_t* wide = static_cast<wchar_t*>(malloc(length * sizeof(wchar_t)));
    if (wide == nullptr)
        return -1;
    mbstowcs(wide, directory, length);
    *out = wide;
    return 0;
}

inline void FillSystemTime(SYSTEMTIME* out, const struct tm& value)
{
    out->wYear = static_cast<uint16_t>(value.tm_year + 1900);
    out->wMonth = static_cast<uint16_t>(value.tm_mon + 1);
    out->wDayOfWeek = static_cast<uint16_t>(value.tm_wday);
    out->wDay = static_cast<uint16_t>(value.tm_mday);
    out->wHour = static_cast<uint16_t>(value.tm_hour);
    out->wMinute = static_cast<uint16_t>(value.tm_min);
    out->wSecond = static_cast<uint16_t>(value.tm_sec);
    out->wMilliseconds = 0;
}

inline void GetLocalTime(SYSTEMTIME* out)
{
    const time_t now = time(nullptr);
    struct tm local {};
    localtime_r(&now, &local);
    FillSystemTime(out, local);
}

inline void GetSystemTime(SYSTEMTIME* out)
{
    const time_t now = time(nullptr);
    struct tm utc {};
    gmtime_r(&now, &utc);
    FillSystemTime(out, utc);
}


// ---------------------------------------------------------------------------
// Critical sections
// ---------------------------------------------------------------------------
#include <pthread.h>

struct CRITICAL_SECTION
{
    pthread_mutex_t mutex;
};

inline void InitializeCriticalSection(CRITICAL_SECTION* section)
{
    pthread_mutex_init(&section->mutex, nullptr);
}
inline void DeleteCriticalSection(CRITICAL_SECTION* section)
{
    pthread_mutex_destroy(&section->mutex);
}
inline void EnterCriticalSection(CRITICAL_SECTION* section)
{
    pthread_mutex_lock(&section->mutex);
}
inline void LeaveCriticalSection(CRITICAL_SECTION* section)
{
    pthread_mutex_unlock(&section->mutex);
}
inline BOOL TryEnterCriticalSection(CRITICAL_SECTION* section)
{
    return pthread_mutex_trylock(&section->mutex) == 0 ? TRUE : FALSE;
}

// ---------------------------------------------------------------------------
// Registry.  Android has no registry; the engine falls back to its launcher
// paths, so every lookup simply reports that the value is absent.
// ---------------------------------------------------------------------------
typedef void* HKEY;
typedef void (*FARPROC)();

static const HKEY HKEY_LOCAL_MACHINE = (HKEY)(uintptr_t)0x80000002u;
static const HKEY HKEY_CURRENT_USER = (HKEY)(uintptr_t)0x80000001u;

static const DWORD KEY_READ = 0x20019u;
static const DWORD KEY_WRITE = 0x20006u;
static const DWORD KEY_WOW64_32KEY = 0x0200u;
static const DWORD REG_OPTION_NON_VOLATILE = 0;
static const DWORD REG_SZ = 1;
static const LONG ERROR_SUCCESS = 0;
static const LONG ERROR_FILE_NOT_FOUND = 2;

inline LONG RegOpenKeyEx(HKEY, const char*, DWORD, DWORD, HKEY* result)
{
    if (result != nullptr)
        *result = nullptr;
    return ERROR_FILE_NOT_FOUND;
}
inline LONG RegQueryValueEx(HKEY, const char*, unsigned long*, unsigned long*, unsigned char*, unsigned long*)
{
    return ERROR_FILE_NOT_FOUND;
}
inline LONG RegCloseKey(HKEY) { return ERROR_SUCCESS; }
inline LONG RegCreateKeyEx(HKEY, const char*, DWORD, char*, DWORD, DWORD, void*, HKEY* result, DWORD*)
{
    if (result != nullptr)
        *result = nullptr;
    return ERROR_SUCCESS;
}
inline LONG RegSetValueEx(HKEY, const char*, DWORD, DWORD, const unsigned char*, DWORD)
{
    return ERROR_SUCCESS;
}
inline LONG RegDeleteKey(HKEY, const char*) { return ERROR_SUCCESS; }
inline LONG RegDeleteValue(HKEY, const char*) { return ERROR_SUCCESS; }

inline FARPROC GetProcAddress(HMODULE, const char*) { return nullptr; }

#ifndef SUCCEEDED
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#endif
#ifndef FAILED
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#endif

inline BOOL SHGetSpecialFolderPath(HWND, char* path, int, BOOL)
{
    if (path == nullptr)
        return FALSE;
    const char* directory = getenv("ZH_USER_DATA_DIR");
    if (directory == nullptr)
        directory = "/storage/emulated/0/Android/data/com.generalsx.android/files/Generals";
    strncpy(path, directory, 259);
    path[259] = 0;
    return TRUE;
}


// ---------------------------------------------------------------------------
// Version, locale and time formatting
// ---------------------------------------------------------------------------
typedef struct _OSVERSIONINFO
{
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    char szCSDVersion[128];
} OSVERSIONINFO;
typedef OSVERSIONINFO OSVERSIONINFOA;

static const DWORD VER_PLATFORM_WIN32_WINDOWS = 1;
static const DWORD VER_PLATFORM_WIN32_NT = 2;
static const DWORD LOCALE_USER_DEFAULT = 0x0400;
static const DWORD DATE_SHORTDATE = 0x00000001;
static const DWORD TIME_NOSECONDS = 0x00000002;

inline BOOL GetVersionEx(OSVERSIONINFO* info)
{
    if (info != nullptr) {
        info->dwPlatformId = VER_PLATFORM_WIN32_NT;
        info->dwMajorVersion = 10;
        info->dwMinorVersion = 0;
        info->dwBuildNumber = 0;
        info->szCSDVersion[0] = 0;
    }
    return TRUE;
}

inline int GetDateFormat(DWORD, DWORD, const SYSTEMTIME* value, const char*, char* buffer, int size)
{
    if (value == nullptr || buffer == nullptr || size <= 0)
        return 0;
    snprintf(buffer, (size_t)size, "%02u/%02u/%04u", value->wMonth, value->wDay, value->wYear);
    return (int)strlen(buffer) + 1;
}

inline int GetTimeFormat(DWORD, DWORD, const SYSTEMTIME* value, const char*, char* buffer, int size)
{
    if (value == nullptr || buffer == nullptr || size <= 0)
        return 0;
    snprintf(buffer, (size_t)size, "%02u:%02u", value->wHour, value->wMinute);
    return (int)strlen(buffer) + 1;
}

inline UINT GetACP() { return 65001; }
inline UINT GetOEMCP() { return 65001; }
inline LCID GetUserDefaultLCID() { return 0x0409; }
inline int GetLocaleInfoA(LCID, DWORD, char*, int) { return 0; }

// ---------------------------------------------------------------------------
// Current directory and file enumeration
// ---------------------------------------------------------------------------
inline DWORD GetCurrentDirectory(DWORD size, char* buffer)
{
    if (buffer == nullptr || size == 0 || getcwd(buffer, (size_t)size) == nullptr)
        return 0;
    return (DWORD)strlen(buffer);
}
inline BOOL SetCurrentDirectory(const char* path) { return chdir(path) == 0 ? TRUE : FALSE; }

struct WIN32_FIND_DATAA
{
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    char cFileName[260];
    char cAlternateFileName[14];
};
typedef WIN32_FIND_DATAA WIN32_FIND_DATA;

static const HANDLE INVALID_HANDLE_VALUE = (HANDLE)(intptr_t)-1;
static const DWORD FILE_ATTRIBUTE_DIRECTORY = 0x10;
static const DWORD FILE_ATTRIBUTE_NORMAL = 0x80;
static const DWORD INVALID_FILE_ATTRIBUTES = 0xFFFFFFFFu;

inline HANDLE FindFirstFile(const char*, WIN32_FIND_DATA*) { return INVALID_HANDLE_VALUE; }
inline BOOL FindNextFile(HANDLE, WIN32_FIND_DATA*) { return FALSE; }
inline BOOL FindClose(HANDLE) { return TRUE; }
inline BOOL DeleteFile(const char* path) { return unlink(path) == 0 ? TRUE : FALSE; }
inline BOOL MoveFile(const char* from, const char* to) { return rename(from, to) == 0 ? TRUE : FALSE; }
inline BOOL RemoveDirectory(const char* path) { return rmdir(path) == 0 ? TRUE : FALSE; }
inline DWORD GetFileAttributes(const char* path)
{
    struct stat info;
    if (path == nullptr || stat(path, &info) != 0)
        return INVALID_FILE_ATTRIBUTES;
    return S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
inline BOOL SetFileAttributes(const char*, DWORD) { return TRUE; }

// ---------------------------------------------------------------------------
// Small CRT/UI helpers
// ---------------------------------------------------------------------------
inline char* itoa(int value, char* buffer, int radix)
{
    if (radix == 10)
        snprintf(buffer, 32, "%d", value);
    else
        snprintf(buffer, 32, "%x", value);
    return buffer;
}


static const UINT MB_ABORTRETRYIGNORE = 0x00000002u;
static const UINT MB_ICONHAND = 0x00000010u;
static const UINT MB_SETFOREGROUND = 0x00010000u;
static const UINT MB_TASKMODAL = 0x00002000u;
static const int IDABORT = 3;
static const int IDRETRY = 4;
static const int IDIGNORE = 5;

inline int MessageBoxA(HWND, const char* text, const char* caption, UINT)
{
    fprintf(stderr, "%s: %s\n", caption != nullptr ? caption : "", text != nullptr ? text : "");
    return IDIGNORE;
}
inline int MessageBoxW(HWND, const wchar_t* text, const wchar_t* caption, UINT)
{
    fprintf(stderr, "%ls: %ls\n", caption != nullptr ? caption : L"", text != nullptr ? text : L"");
    return IDIGNORE;
}
inline void __debugbreak() { raise(SIGTRAP); }

inline char* GetCommandLineA() { static char empty[] = ""; return empty; }
inline wchar_t* GetCommandLineW() { static wchar_t empty[] = L""; return empty; }
inline HMODULE GetModuleHandle(const char* name) { return GetModuleHandleA(name); }
inline HMODULE LoadLibrary(const char*) { return nullptr; }
inline BOOL FreeLibrary(HMODULE) { return TRUE; }

static const DWORD REG_DWORD = 4;


// Wide date/time, shell and error-formatting helpers.
static const DWORD TIME_FORCE24HOURFORMAT = 0x00000008;
static const DWORD TIME_NOTIMEMARKER = 0x00000004;

inline int GetDateFormatW(DWORD, DWORD, const SYSTEMTIME* value, const wchar_t*, wchar_t* buffer, int size)
{
    if (value == nullptr || buffer == nullptr || size <= 0)
        return 0;
    swprintf(buffer, (size_t)size, L"%02u/%02u/%04u", value->wMonth, value->wDay, value->wYear);
    return (int)wcslen(buffer) + 1;
}
inline int GetTimeFormatW(DWORD, DWORD, const SYSTEMTIME* value, const wchar_t*, wchar_t* buffer, int size)
{
    if (value == nullptr || buffer == nullptr || size <= 0)
        return 0;
    swprintf(buffer, (size_t)size, L"%02u:%02u", value->wHour, value->wMinute);
    return (int)wcslen(buffer) + 1;
}
inline int _access(const char* path, int mode) { return access(path, mode); }
inline int _wtoi(const wchar_t* text) { return (int)wcstol(text, nullptr, 10); }

static const int VK_RETURN = 0x0D;
static const int _P_NOWAIT = 0;
inline int _spawnl(int, const char*, const char*, ...) { return -1; }

typedef void* LPITEMIDLIST;
static const int CSIDL_DESKTOPDIRECTORY = 0x0010;
inline HRESULT SHGetSpecialFolderLocation(HWND, int, LPITEMIDLIST* result)
{
    if (result != nullptr)
        *result = nullptr;
    return -1;
}
inline BOOL SHGetPathFromIDList(LPITEMIDLIST, char* path)
{
    if (path != nullptr)
        path[0] = 0;
    return FALSE;
}

static const DWORD FORMAT_MESSAGE_FROM_SYSTEM = 0x00001000;
static const LCID LOCALE_SYSTEM_DEFAULT = 0x0800;
inline DWORD FormatMessage(DWORD, const void*, DWORD code, DWORD, char* buffer, DWORD size, void*)
{
    if (buffer == nullptr || size == 0)
        return 0;
    snprintf(buffer, (size_t)size, "%s", strerror((int)code));
    return 0;
}

inline DWORD GetLastError() { return (DWORD)errno; }
inline void SetLastError(DWORD) {}

inline DWORD FormatMessageW(DWORD, const void*, DWORD code, DWORD, wchar_t* buffer, DWORD size, void*)
{
    if (buffer == nullptr || size == 0)
        return 0;
    const size_t converted = mbstowcs(buffer, strerror((int)code), (size_t)size - 1);
    if (converted == (size_t)-1)
        buffer[0] = 0;
    else
        buffer[converted] = 0;
    return 0;
}
inline DWORD FormatMessageA(DWORD, const void*, DWORD code, DWORD, char* buffer, DWORD size, void*)
{
    if (buffer == nullptr || size == 0)
        return 0;
    snprintf(buffer, (size_t)size, "%s", strerror((int)code));
    return 0;
}

struct MEMORYSTATUS
{
    DWORD dwLength;
    DWORD dwMemoryLoad;
    DWORD dwTotalPhys;
    DWORD dwAvailPhys;
    DWORD dwTotalPageFile;
    DWORD dwAvailPageFile;
    DWORD dwTotalVirtual;
    DWORD dwAvailVirtual;
};
inline void GlobalMemoryStatus(MEMORYSTATUS* status)
{
    if (status != nullptr) {
        memset(status, 0, sizeof(*status));
        status->dwLength = sizeof(*status);
    }
}


// Parameter annotations and SNMP opaque types used by GameSpy helpers.
#ifndef IN
#define IN
#endif
#ifndef OUT
#define OUT
#endif
#ifndef OPTIONAL
#define OPTIONAL
#endif
typedef void VOID;
struct AsnObjectIdentifier { unsigned int idLength; unsigned int* ids; };
struct AsnAny
{
    union
    {
        int number;
        struct { unsigned char* stream; } address;
    } asnValue;
};
struct RFC1157VarBind { AsnObjectIdentifier name; AsnAny value; };
struct RFC1157VarBindList { RFC1157VarBind* list; unsigned int len; };
typedef RFC1157VarBindList SnmpVarBindList;
typedef int AsnInteger32;
typedef int AsnInteger;
static const int SNMP_PDU_GETNEXT = 1;

struct LARGE_INTEGER { int64_t QuadPart; };
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* frequency)
{
    if (frequency != nullptr)
        frequency->QuadPart = 1000000000LL;
    return TRUE;
}
inline BOOL QueryPerformanceCounter(LARGE_INTEGER* counter)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (counter != nullptr)
        counter->QuadPart = (int64_t)now.tv_sec * 1000000000LL + now.tv_nsec;
    return TRUE;
}
inline DWORD GetModuleFileNameW(HMODULE, wchar_t* buffer, DWORD size)
{
    if (buffer != nullptr && size != 0)
        buffer[0] = 0;
    return 0;
}

// Process and synchronisation objects.  Android does not provide these Win32
// objects; callers that only need them to exist get a harmless handle.
static const DWORD INFINITE = 0xFFFFFFFFu;
static const DWORD WAIT_OBJECT_0 = 0;
static const DWORD ERROR_ALREADY_EXISTS = 183;
static const DWORD STARTF_USESTDHANDLES = 0x00000100u;
static const DWORD STARTF_FORCEOFFFEEDBACK = 0x00000080u;
static const UINT MB_OK = 0x00000000u;
static const UINT MB_ICONERROR = 0x00000010u;
static const UINT MB_SYSTEMMODAL = 0x00001000u;
static const int SW_HIDE = 0;

struct SECURITY_ATTRIBUTES
{
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
};
struct STARTUPINFOW
{
    DWORD cb;
    wchar_t* lpReserved;
    wchar_t* lpDesktop;
    wchar_t* lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow;
    WORD cbReserved2;
    BYTE* lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
};
struct PROCESS_INFORMATION
{
    HANDLE hProcess;
    HANDLE hThread;
    DWORD dwProcessId;
    DWORD dwThreadId;
};

inline HANDLE CreateMutex(void*, BOOL, const char*) { return (HANDLE)(intptr_t)1; }
inline HANDLE CreateJobObjectW(void*, const wchar_t*) { return (HANDLE)(intptr_t)1; }
inline BOOL CloseHandle(HANDLE) { return TRUE; }
inline DWORD WaitForSingleObject(HANDLE, DWORD) { return WAIT_OBJECT_0; }
inline BOOL ReleaseMutex(HANDLE) { return TRUE; }
inline HANDLE CreateEvent(void*, BOOL, BOOL, const char*) { return (HANDLE)(intptr_t)1; }
inline BOOL SetEvent(HANDLE) { return TRUE; }
inline BOOL ResetEvent(HANDLE) { return TRUE; }
inline BOOL CreateProcessW(const wchar_t*, wchar_t*, SECURITY_ATTRIBUTES*, SECURITY_ATTRIBUTES*, BOOL, DWORD, void*, const wchar_t*, STARTUPINFOW*, PROCESS_INFORMATION*)
{
    return FALSE;
}
inline BOOL CreateProcessA(const char*, char*, SECURITY_ATTRIBUTES*, SECURITY_ATTRIBUTES*, BOOL, DWORD, void*, const char*, STARTUPINFOW*, PROCESS_INFORMATION*)
{
    return FALSE;
}
inline BOOL RemoveFontResource(const char*) { return TRUE; }
inline BOOL RemoveFontResourceW(const wchar_t*) { return TRUE; }

#ifndef MAKEWORD
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#endif
#ifndef iswascii
#define iswascii(c) isascii(c)
#endif
#ifndef _isnan
#define _isnan(x) isnan(x)
#endif
#ifndef _finite
#define _finite(x) isfinite(x)
#endif

inline void _fpreset() {}
inline unsigned int _statusfp() { return 0; }
static const unsigned int _MCW_RC = 0x00000300u;
static const unsigned int _MCW_PC = 0x00030000u;
static const unsigned int _RC_NEAR = 0x00000000u;
static const unsigned int _PC_24 = 0x00020000u;
inline unsigned int _controlfp(unsigned int, unsigned int) { return 0; }
inline int _controlfp_s(unsigned int*, unsigned int, unsigned int) { return 0; }

#ifndef _stat
#define _stat stat
#endif
#ifndef _S_IFDIR
#define _S_IFDIR S_IFDIR
#endif

inline int __argc = 0;
inline char** __argv = nullptr;


typedef struct _EXCEPTION_POINTERS EXCEPTION_POINTERS;
inline void InstallThreadExceptionTranslator(...) {}
inline int MessageBox(HWND window, const char* text, const char* caption, UINT flags)
{
    return MessageBoxA(window, text, caption, flags);
}

inline BOOL ShowWindow(HWND, int) { return TRUE; }
inline DWORD GetCurrentTime() { return (DWORD)((clock() * 1000) / CLOCKS_PER_SEC); }
static const UINT GMEM_FIXED = 0;
template <typename Function>
inline HANDLE CreateThread(void*, size_t, Function, void*, DWORD, void*)
{
    return (HANDLE)(intptr_t)1;
}
inline BOOL TerminateThread(HANDLE, DWORD) { return TRUE; }
inline BOOL TerminateProcess(HANDLE, UINT) { return TRUE; }
inline BOOL GetExitCodeProcess(HANDLE, DWORD* code)
{
    if (code != nullptr)
        *code = 0;
    return TRUE;
}
inline BOOL CreatePipe(...) { return FALSE; }
inline BOOL ReadFile(...) { return FALSE; }
inline BOOL PeekNamedPipe(...) { return FALSE; }
inline BOOL AssignProcessToJobObject(HANDLE, HANDLE) { return TRUE; }
typedef int JOBOBJECTINFOCLASS;
static const DWORD JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE = 0x00002000u;
static const JOBOBJECTINFOCLASS JobObjectExtendedLimitInformation = 9;
struct JOBOBJECT_BASIC_LIMIT_INFORMATION
{
    int64_t PerProcessUserTimeLimit;
    int64_t PerJobUserTimeLimit;
    DWORD LimitFlags;
    size_t MinimumWorkingSetSize;
    size_t MaximumWorkingSetSize;
    DWORD ActiveProcessLimit;
    uintptr_t Affinity;
    DWORD PriorityClass;
    DWORD SchedulingClass;
};
struct IO_COUNTERS
{
    uint64_t ReadOperationCount;
    uint64_t WriteOperationCount;
    uint64_t OtherOperationCount;
    uint64_t ReadTransferCount;
    uint64_t WriteTransferCount;
    uint64_t OtherTransferCount;
};
struct JOBOBJECT_EXTENDED_LIMIT_INFORMATION
{
    JOBOBJECT_BASIC_LIMIT_INFORMATION BasicLimitInformation;
    IO_COUNTERS IoInfo;
    size_t ProcessMemoryLimit;
    size_t JobMemoryLimit;
    size_t PeakProcessMemoryUsed;
    size_t PeakJobMemoryUsed;
};
inline BOOL SetHandleInformation(HANDLE, DWORD, DWORD) { return TRUE; }
inline BOOL SetInformationJobObject(HANDLE, JOBOBJECTINFOCLASS, const void*, DWORD) { return TRUE; }
inline void* GlobalAlloc(UINT, size_t size) { return malloc(size); }
inline void* GlobalFree(void* pointer) { free(pointer); return nullptr; }
#ifndef _open
#define _open open
#endif
static const DWORD HANDLE_FLAG_INHERIT = 1;
typedef void* HKL;
inline HKL GetKeyboardLayout(DWORD) { return nullptr; }
inline int AddFontResource(const char*) { return 1; }
inline int AddFontResourceW(const wchar_t*) { return 1; }
inline int _close(int descriptor) { return close(descriptor); }
#ifndef _S_IWRITE
#define _S_IWRITE S_IWRITE
#endif
#ifndef _S_IREAD
#define _S_IREAD S_IREAD
#endif
#ifndef _O_RDWR
#define _O_RDWR O_RDWR
#endif
#ifndef _O_CREAT
#define _O_CREAT O_CREAT
#endif

#include "winsock.h"


#ifndef LOBYTE
#define LOBYTE(w) ((BYTE)((w) & 0xFF))
#endif
#ifndef HIBYTE
#define HIBYTE(w) ((BYTE)(((w) >> 8) & 0xFF))
#endif
#ifndef LOWORD
#define LOWORD(l) ((WORD)((l) & 0xFFFF))
#endif
#ifndef HIWORD
#define HIWORD(l) ((WORD)(((l) >> 16) & 0xFFFF))
#endif

#endif // !_WIN32

#endif // PLATFORM_WIN32COMPAT_H
