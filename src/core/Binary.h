#pragma once
#include "core/Common.h"
#include <span>
#include <stdexcept>
#include <windows.h>

#ifdef _WIN32
#include <wincrypt.h>
#endif
namespace sf {
inline std::string encodeBase64(std::span<const unsigned char> bytes) {
    if (bytes.empty())
        return {};
#ifndef _WIN32
    constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string result;
    result.reserve((bytes.size()+2)/3*4);
    for(size_t n=0;n<bytes.size();n+=3) {
        unsigned value=unsigned(bytes[n])<<16;
        if(n+1<bytes.size())value|=unsigned(bytes[n+1])<<8;
        if(n+2<bytes.size())value|=bytes[n+2];
        result+=alphabet[value>>18];result+=alphabet[(value>>12)&63];
        result+=n+1<bytes.size()?alphabet[(value>>6)&63]:'=';
        result+=n+2<bytes.size()?alphabet[value&63]:'=';
    }
    return result;
#else
    DWORD size = 0;
    if (!CryptBinaryToStringA(bytes.data(), DWORD(bytes.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
                              nullptr, &size))
        throw std::runtime_error("Unable to encode plugin state");
    std::string result(size, '\0');
    if (!CryptBinaryToStringA(bytes.data(), DWORD(bytes.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
                              result.data(), &size))
        throw std::runtime_error("Unable to encode plugin state");
    result.resize(size);
    if (!result.empty() && result.back() == '\0')
        result.pop_back();
    return result;
#endif
}
inline std::vector<unsigned char> decodeBase64(const std::string &text, size_t maximum = 4 * 1024 * 1024) {
    if (text.empty())
        return {};
    if (text.size() > 4 * ((maximum + 2) / 3) || text.size() % 4)
        throw std::runtime_error("Invalid or oversized base64 plugin state");
    for (char c : text)
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' ||
              c == '/' || c == '='))
            throw std::runtime_error("Invalid base64 plugin state");
#ifndef _WIN32
    auto value=[](char c)->unsigned { if(c>='A'&&c<='Z')return c-'A';if(c>='a'&&c<='z')return c-'a'+26;if(c>='0'&&c<='9')return c-'0'+52;return c=='+'?62:63; };
    std::vector<unsigned char> bytes;
    for(size_t n=0;n<text.size();n+=4) {
        bool p2=text[n+2]=='=',p3=text[n+3]=='=';
        if(text[n]=='='||text[n+1]=='='||(p2&&!p3)||((p2||p3)&&n+4!=text.size()))throw std::runtime_error("Invalid base64 plugin state");
        unsigned a=value(text[n]),b=value(text[n+1]),c=p2?0:value(text[n+2]),d=p3?0:value(text[n+3]);
        if((p2&&(b&15))||(!p2&&p3&&(c&3)))throw std::runtime_error("Invalid base64 padding");
        bytes.push_back((a<<2)|(b>>4));if(!p2)bytes.push_back((b<<4)|(c>>2));if(!p3)bytes.push_back((c<<6)|d);
    }
    if(bytes.size()>maximum)throw std::runtime_error("Oversized base64 plugin state");
    return bytes;
#else
    DWORD count = 0;
    if (!CryptStringToBinaryA(text.data(), DWORD(text.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT,
                              nullptr, &count, nullptr, nullptr) ||
        count > maximum)
        throw std::runtime_error("Invalid base64 plugin state");
    std::vector<unsigned char> bytes(count);
    if (!CryptStringToBinaryA(text.data(), DWORD(text.size()), CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT,
                              bytes.data(), &count, nullptr, nullptr))
        throw std::runtime_error("Unable to decode plugin state");
    return bytes;
#endif
}
} // namespace sf
