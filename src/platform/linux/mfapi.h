#pragma once
#include <windows.h>
constexpr unsigned MF_VERSION=0;
inline HRESULT MFStartup(unsigned) { return S_OK; }
inline HRESULT MFShutdown() { return S_OK; }
