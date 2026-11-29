#pragma once
#ifdef _WIN32
#include "../../vendor/shaderixel/src/core/Common.h"
#else
// Shaderixel's Windows path helper stays pinned; adapt native UTF-8 paths here.
#define Utf8Path ShaderixelWindowsUtf8Path
#include "../../vendor/shaderixel/src/core/Common.h"
#undef Utf8Path
namespace sx {
inline std::filesystem::path Utf8Path(const std::string &text) { return std::filesystem::path(text); }
}
#endif
namespace sx {
inline std::string PathText(const std::filesystem::path &path) {
    auto value=path.u8string();
    return std::string(reinterpret_cast<const char*>(value.data()),value.size());
}
inline std::wstring PathWide(const std::filesystem::path &path) { return Widen(PathText(path)); }
}
