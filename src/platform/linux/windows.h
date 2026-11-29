#pragma once
// Small POSIX adapter for the host's file/process utilities, using DXVK's ABI types.
// Windowing, media and audio use SDL/FFmpeg directly; no Windows runtime is loaded.
#include <dxvk/windows.h>
#include <chrono>
#include <cwchar>
#include <filesystem>
#include <string>
#include <thread>
#include <cstdint>
#include <cstring>
#include <cwctype>
struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct STARTUPINFOW { DWORD cb=0, dwFlags=0; WORD wShowWindow=0; };
struct PROCESS_INFORMATION { HANDLE hProcess=nullptr, hThread=nullptr; DWORD dwProcessId=0, dwThreadId=0; };

constexpr DWORD GENERIC_READ=0x80000000u, GENERIC_WRITE=0x40000000u;
constexpr DWORD FILE_SHARE_READ=1, FILE_SHARE_WRITE=2, FILE_SHARE_DELETE=4;
constexpr DWORD CREATE_NEW=1, CREATE_ALWAYS=2, OPEN_EXISTING=3, FILE_ATTRIBUTE_NORMAL=0x80;
constexpr DWORD PAGE_READONLY=2, PAGE_READWRITE=4, FILE_MAP_READ=4, FILE_MAP_ALL_ACCESS=0xf001f;
constexpr DWORD MOVEFILE_REPLACE_EXISTING=1, MOVEFILE_WRITE_THROUGH=8, ERROR_FILE_EXISTS=80;
constexpr DWORD INFINITE=0xffffffffu;
constexpr DWORD PROCESS_QUERY_LIMITED_INFORMATION=0x1000, SYNCHRONIZE=0x100000;
constexpr DWORD CREATE_NO_WINDOW=0x08000000, CREATE_NEW_PROCESS_GROUP=0x200, CREATE_BREAKAWAY_FROM_JOB=0x1000000;
constexpr DWORD STARTF_USESHOWWINDOW=1, STD_INPUT_HANDLE=DWORD(-10), STD_OUTPUT_HANDLE=DWORD(-11), STD_ERROR_HANDLE=DWORD(-12);
constexpr int SW_HIDE=0, SW_SHOW=5, SW_SHOWNORMAL=1, MAX_PATH=32768, CP_UTF8=65001, MAP_COMPOSITE=0x40;
constexpr DWORD COINIT_APARTMENTTHREADED=2, COINIT_MULTITHREADED=0;
inline HRESULT CoInitializeEx(void *, DWORD) { return S_OK; }
inline void CoUninitialize() {}
inline void Sleep(DWORD ms) { if (ms) std::this_thread::sleep_for(std::chrono::milliseconds(ms)); else std::this_thread::yield(); }
DWORD GetCurrentProcessId();
uint64_t GetTickCount64();
HANDLE GetCurrentProcess();
DWORD GetProcessId(HANDLE);
HANDLE OpenProcess(DWORD, BOOL, DWORD);
BOOL GetProcessTimes(HANDLE,FILETIME*,FILETIME*,FILETIME*,FILETIME*);
BOOL CloseHandle(HANDLE);
BOOL TerminateProcess(HANDLE,UINT);
DWORD WaitForSingleObject(HANDLE,DWORD);
BOOL GetExitCodeProcess(HANDLE,DWORD*);
DWORD GetLastError();
HANDLE CreateFileW(const std::filesystem::path &,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
HANDLE CreateFileMappingW(HANDLE,void*,DWORD,DWORD,DWORD,const wchar_t*);
void *MapViewOfFile(HANDLE,DWORD,DWORD,DWORD,size_t);
BOOL UnmapViewOfFile(const void *);
BOOL GetFileSizeEx(HANDLE,LARGE_INTEGER*);
BOOL DeleteFileW(const std::filesystem::path &);
BOOL MoveFileExW(const std::filesystem::path &,const std::filesystem::path &,DWORD);
DWORD GetTempPathW(DWORD,wchar_t*);
UINT GetTempFileNameW(const wchar_t*,const wchar_t*,UINT,wchar_t*);
DWORD GetModuleFileNameW(HMODULE,wchar_t*,DWORD);
DWORD GetEnvironmentVariableW(const wchar_t*,wchar_t*,DWORD);
BOOL SetEnvironmentVariableW(const wchar_t*,const wchar_t*);
BOOL CreateProcessW(const std::filesystem::path &,wchar_t*,void*,void*,BOOL,DWORD,void*,const std::filesystem::path &,STARTUPINFOW*,PROCESS_INFORMATION*);
HMODULE LoadLibraryExW(const std::filesystem::path &,HANDLE,DWORD);
void *GetProcAddress(HMODULE,const char*);
BOOL FreeLibrary(HMODULE);
constexpr DWORD LOAD_WITH_ALTERED_SEARCH_PATH=8, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR=0x100, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS=0x1000;
HANDLE GetStdHandle(DWORD);
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
inline int _wtoi(const wchar_t *s) { return int(wcstol(s,nullptr,10)); }
inline double _wtof(const wchar_t *s) { return wcstod(s,nullptr); }
inline int _wcsicmp(const wchar_t *a,const wchar_t *b) { return wcscasecmp(a,b); }
inline size_t strnlen_s(const char *s,size_t n) { return strnlen(s,n); }
inline void OutputDebugStringA(const char *s) { fputs(s,stderr); }
DWORD CharLowerBuffW(wchar_t *,DWORD);
int FoldStringW(DWORD,const wchar_t*,int,wchar_t*,int);
int MultiByteToWideChar(UINT,DWORD,const char*,int,wchar_t*,int);
int WideCharToMultiByte(UINT,DWORD,const wchar_t*,int,char*,int,void*,void*);
inline HWND GetActiveWindow() { return nullptr; }
#ifndef IID_PPV_ARGS
#define IID_PPV_ARGS(pp) __uuidof_var(**(pp)), reinterpret_cast<void **>(pp)
#endif

inline BOOL CreateProcessW(const std::filesystem::path &exe,wchar_t *line,void *a,void *b,BOOL c,DWORD d,void *e,std::nullptr_t,STARTUPINFOW *f,PROCESS_INFORMATION *g) { return CreateProcessW(exe,line,a,b,c,d,e,std::filesystem::path{},f,g); }

void sfCancelStdio();

struct SYSTEMTIME { WORD wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds; };
void GetLocalTime(SYSTEMTIME*);

#include <cstdlib>
#include <cstdarg>
#include <cstdio>
constexpr size_t _TRUNCATE=size_t(-1);
inline int vsnprintf_s(char *buffer,size_t size,size_t,const char *format,va_list arguments){return vsnprintf(buffer,size,format,arguments);}
template<size_t N> int strncpy_s(char (&buffer)[N],const char *text,size_t){return snprintf(buffer,N,"%s",text);}
inline void *_aligned_malloc(size_t size,size_t alignment){void *value=nullptr;return posix_memalign(&value,alignment,size)?nullptr:value;}
inline void _aligned_free(void *value){free(value);}

std::filesystem::path sfWidePath(const wchar_t*);
inline HANDLE CreateFileW(const wchar_t*p,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE f){return CreateFileW(sfWidePath(p),a,b,c,d,e,f);}
inline HMODULE LoadLibraryExW(const wchar_t*p,HANDLE h,DWORD f){return LoadLibraryExW(sfWidePath(p),h,f);}

struct BITMAPINFOHEADER { DWORD biSize; LONG biWidth,biHeight; WORD biPlanes,biBitCount; DWORD biCompression,biSizeImage; LONG biXPelsPerMeter,biYPelsPerMeter; DWORD biClrUsed,biClrImportant; };
static_assert(sizeof(BITMAPINFOHEADER)==40);
constexpr DWORD BI_RGB=0;
