#pragma once
#ifdef _WIN32
#define SF_WMAIN wmain
#else
#include <windows.h>
#include <string>
#include <vector>
int sfWideMain(int, wchar_t **);
int main(int argc, char **argv) {
    std::vector<std::wstring> words;
    for(int i=0;i<argc;++i){int n=MultiByteToWideChar(CP_UTF8,0,argv[i],int(strlen(argv[i])),nullptr,0);std::wstring w(n,0);MultiByteToWideChar(CP_UTF8,0,argv[i],int(strlen(argv[i])),w.data(),n);words.push_back(std::move(w));}
    std::vector<wchar_t*> args;for(auto &word:words)args.push_back(word.data());args.push_back(nullptr);
    return sfWideMain(argc,args.data());
}
#define SF_WMAIN sfWideMain
#endif
