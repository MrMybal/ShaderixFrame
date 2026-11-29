#pragma once
#ifdef _WIN32
#define SF_NATIVE_GAIN_LIBRARY "native_gain.dll"
#define SF_NATIVE_LATENCY_LIBRARY "native_latency.dll"
#define SF_NATIVE_WORKER L"ShaderixFramePluginWorker.exe"
#define SF_VST3_WORKER L"CyDAWPluginWorker.exe"
#define SF_OFX_WORKER L"ShaderixFrameOfxWorker.exe"
#define SF_OFX_BUNDLE L"Win64"
#define SF_INSTALL_ENGINE "cyinstall.exe"
#define SF_INSTALL_UI "cyinstall-ui.exe"
#else
#define SF_NATIVE_GAIN_LIBRARY "native_gain.so"
#define SF_NATIVE_LATENCY_LIBRARY "native_latency.so"
#define SF_NATIVE_WORKER L"ShaderixFramePluginWorker"
#define SF_VST3_WORKER L"CyDAWPluginWorker"
#define SF_OFX_WORKER L"ShaderixFrameOfxWorker"
#define SF_OFX_BUNDLE L"Linux-x86-64"
#define SF_INSTALL_ENGINE "cyinstall"
#define SF_INSTALL_UI "cyinstall-ui"
#endif
