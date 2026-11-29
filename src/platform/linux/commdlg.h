#pragma once
#include <windows.h>
struct OPENFILENAMEW { DWORD lStructSize=0; HWND hwndOwner=nullptr; const wchar_t *lpstrFilter=nullptr; wchar_t *lpstrFile=nullptr; DWORD nMaxFile=0; const wchar_t *lpstrDefExt=nullptr; DWORD Flags=0; };
constexpr DWORD OFN_NOCHANGEDIR=8,OFN_PATHMUSTEXIST=0x800,OFN_OVERWRITEPROMPT=2,OFN_FILEMUSTEXIST=0x1000;
BOOL GetOpenFileNameW(OPENFILENAMEW*);
BOOL GetSaveFileNameW(OPENFILENAMEW*);
namespace sf::platform { std::string chooseFolder(const std::string &title); }
