#include "ui/EnglishPanels.h"
#include "ui/Editor.h"
#include "ui/UiPreferences.h"
#include "ui/Assistant.h"
#include "ui/UiAutomation.h"
#include "mcp/Cli.h"
#include "mcp/Insight.h"
#include "update/Installer.h"
#include "core/Version.h"
#include <atomic>
#include <fstream>
#include <imgui_impl_dx11.h>
#ifdef _WIN32
#include <imgui_impl_win32.h>
#else
#include <imgui_impl_sdl2.h>
#include <SDL.h>
#include "platform/Vulkan.h"
#include <unistd.h>
#include <csignal>
#endif
#include <imgui_internal.h>
#include <mfapi.h>
#include <shellapi.h>
#include <thread>

#ifdef _WIN32
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
#endif
namespace {
sf::Com<IDXGISwapChain> swapChain;
sf::Com<ID3D11RenderTargetView> backTarget;
sf::Com<ID3D11Device> device;
sf::Com<ID3D11DeviceContext> context;
sf::Editor *editor = nullptr;
unsigned pendingWidth = 0, pendingHeight = 0;
bool closing = false, closeRequested = false;
void target() {
    sf::Com<ID3D11Texture2D> t;
    sf::check(swapChain->GetBuffer(0, IID_PPV_ARGS(&t)), "Swapchain");
    sf::check(device->CreateRenderTargetView(t.Get(), nullptr, &backTarget), "GPU window");
}
#ifdef _WIN32
LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM a, LPARAM b) {
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(w, msg, a, b))
        return true;
    switch (msg) {
    case WM_SIZE:
        if (a != SIZE_MINIMIZED) {
            pendingWidth = LOWORD(b);
            pendingHeight = HIWORD(b);
        }
        return 0;
    case WM_DPICHANGED: {
        const auto* rect=reinterpret_cast<RECT*>(b);
        SetWindowPos(w,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    case WM_CLOSE:
        closeRequested = true;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_DROPFILES: {
        auto drop = reinterpret_cast<HDROP>(a);
        UINT count = DragQueryFileW(drop, 0xffffffff, nullptr, 0);
        for (UINT i = 0; i < count; ++i) {
            wchar_t p[32768];
            DragQueryFileW(drop, i, p, 32768);
            if (editor)
                editor->drop(sx::Narrow(p));
        }
        DragFinish(drop);
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((a & 0xfff0) == SC_KEYMENU)
            return 0;
    }
    return DefWindowProcW(w, msg, a, b);
}
#else
SDL_Window *sdlWindow=nullptr;
volatile std::sig_atomic_t linuxCloseRequested=0;
void requestLinuxClose(int){linuxCloseRequested=1;}
float windowDpi(){int display=SDL_GetWindowDisplayIndex(sdlWindow);float dpi=96;if(SDL_GetDisplayDPI(display,&dpi,nullptr,nullptr)!=0||!std::isfinite(dpi)||dpi<=0)return 1.f;return std::clamp(dpi/96.f,.5f,4.f);}
SDL_Window *viewportWindow(ImGuiViewport *vp){return SDL_GetWindowFromID(Uint32(uintptr_t(vp->PlatformHandle)));}
#endif
void capture(const std::string &path) {
    sf::Com<ID3D11Texture2D> t;
    swapChain->GetBuffer(0, IID_PPV_ARGS(&t));
    D3D11_TEXTURE2D_DESC d;
    t->GetDesc(&d);
    unsigned w = d.Width, h = d.Height;
    d.BindFlags = 0;
    d.Usage = D3D11_USAGE_STAGING;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    d.MiscFlags = 0;
    sf::Com<ID3D11Texture2D> stage;
    sf::check(device->CreateTexture2D(&d, nullptr, &stage), "Capture UI");
    context->CopyResource(stage.Get(), t.Get());
    D3D11_MAPPED_SUBRESOURCE mapped;
    sf::check(context->Map(stage.Get(), 0, D3D11_MAP_READ, 0, &mapped), "Capture pixels");
    sf::Image image;
    image.width = w;
    image.height = h;
    image.pixels.resize(size_t(w) * h * 4);
    for (unsigned y = 0; y < h; ++y) {
        auto *dst = image.pixels.data() + size_t(y) * w * 4;
        auto *src = static_cast<unsigned char *>(mapped.pData) + size_t(y) * mapped.RowPitch;
        for (unsigned x = 0; x < w; ++x) {
            dst[x * 4] = src[x * 4 + 2];
            dst[x * 4 + 1] = src[x * 4 + 1];
            dst[x * 4 + 2] = src[x * 4];
            dst[x * 4 + 3] = 255;
        }
    }
    context->Unmap(stage.Get(), 0);
    sf::writePng(image, path);
}
} // namespace
#ifdef _WIN32
#define SF_WINDOW_DPI() ImGui_ImplWin32_GetDpiScaleForHwnd(window)
#define SF_VIEWPORT_EXISTS(vp) IsWindow(static_cast<HWND>((vp)->PlatformHandle))
#else
#define SF_WINDOW_DPI() windowDpi()
#define SF_VIEWPORT_EXISTS(vp) (viewportWindow(vp)!=nullptr)
#endif
#ifdef _WIN32
int main() {
#else
int main(int nativeArgc, char **nativeArgv) {
#endif
    sf::InsightSession insight;
    CYMCP_INSIGHT_THREAD_NAME("ShaderixFrame/Main");
    bool mcp = false, hidden = false, cli = false, assistantVisible = false, httpMcp = false, allowChanges = false, compactMcp = false;
    std::string automationConfig, connectionInfo, accessProfile;
    std::string updatedFrom, installerReport;
    bool noUpdateCheck = false, checkUpdates = false;
    std::vector<std::string> cliArguments;
    std::vector<std::string> updateArguments;
    std::string snapshot, projectPath, view, recoveryDir, viewportReport;
    std::string manualTopic, manualLanguage, helpAnchor, helpMedia, helpNote, helpReport;
    std::string uiTheme, uiDensity, uiLocale;float uiScale=0;
    int snapshotFrames = 10, startMode = -1;
    std::string modeReport, modeIni;
    sf::Json modeResults = sf::Json::Array();
    bool modeFailure = false;
    float timelineZoom = 0, viewZoom = 0;
    double timelineStart = 0, startTime = -1;
    std::string sourceMedia;
    bool prerender = false, compare = false;
    int selectClip = -1, clipMenu = -1;
    std::string paletteQuery;
    int browserKind = -1;
    bool palette = false;
    int guides = 0;
    bool viewportRendered = false, viewportClosed = false;
#ifdef _WIN32
    int argc = 0;
    auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
#else
    int argc=nativeArgc;
    std::vector<std::wstring> argumentWords;
    for(int i=0;i<argc;++i)argumentWords.push_back(sx::Widen(nativeArgv[i]));
    std::vector<const wchar_t*> argv;
    for(auto &word:argumentWords)argv.push_back(word.c_str());
    setenv("DXVK_WSI_DRIVER","SDL2",0);
    setlocale(LC_ALL,"");
    std::signal(SIGTERM,requestLinuxClose);std::signal(SIGINT,requestLinuxClose);
#endif
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        // Keep persistent launch options; one-shot captures and the previous update
        // marker must not be replayed. The active document is supplied at menu time.
        if (a == L"--hidden" || a == L"--warp" || a == L"--assistant" ||
            a == L"--mcp-http" || a == L"--no-update-check" || a == L"--allow-changes" ||
            a.starts_with(L"--mcp-info=") || a.starts_with(L"--installer-report=") ||
            a.starts_with(L"--mcp-profile=") || a.starts_with(L"--automation-config="))
            updateArguments.push_back(sx::Narrow(a));
        if(a!=L"--cli")cliArguments.push_back(sx::Narrow(a));
        if(a==L"--cli")cli=true;
        else if(a==L"--assistant")assistantVisible=true;
        else if(a==L"--no-update-check")noUpdateCheck=true;
        else if(a==L"--check-updates")checkUpdates=true;
        else if(a==L"--cy-updated-from" && i+1<argc)updatedFrom=sx::Narrow(argv[++i]);
        else if(a.starts_with(L"--installer-report="))installerReport=sx::Narrow(a.substr(19));
        else if(a==L"--mcp-http")httpMcp=true;
        else if(a==L"--allow-changes")allowChanges=true;
        else if(a==L"--mcp-compact"){mcp=true;compactMcp=true;}
        else if(a.starts_with(L"--automation-config="))automationConfig=sx::Narrow(a.substr(20));
        else if(a.starts_with(L"--mcp-profile="))accessProfile=sx::Narrow(a.substr(14));
        else if(a.starts_with(L"--mcp-info="))connectionInfo=sx::Narrow(a.substr(11));
        else if(a.starts_with(L"--ui-theme="))uiTheme=sx::Narrow(a.substr(11));
        else if(a.starts_with(L"--ui-density="))uiDensity=sx::Narrow(a.substr(13));
        else if(a.starts_with(L"--help-topic="))manualTopic=sx::Narrow(a.substr(13));
        else if(a.starts_with(L"--help-language="))manualLanguage=sx::Narrow(a.substr(16));
        else if(a.starts_with(L"--help-section="))helpAnchor=sx::Narrow(a.substr(15));
        else if(a.starts_with(L"--help-media="))helpMedia=sx::Narrow(a.substr(13));
        else if(a.starts_with(L"--help-note="))helpNote=sx::Narrow(a.substr(12));
        else if(a.starts_with(L"--help-url-report="))helpReport=sx::Narrow(a.substr(18));
        else if(a.starts_with(L"--manual-topic="))manualTopic=sx::Narrow(a.substr(15));
        else if(a.starts_with(L"--manual-language="))manualLanguage=sx::Narrow(a.substr(18));
        else if(a.starts_with(L"--ui-locale="))uiLocale=sx::Narrow(a.substr(12));
        else if(a.starts_with(L"--ui-scale="))uiScale=std::clamp(float(_wtof(a.substr(11).c_str())),.5f,4.f);
        else if (a == L"--mcp")
            mcp = true;
        else if (a == L"--hidden")
            hidden = true;
        else if (a == L"--warp")
            SetEnvironmentVariableW(L"SF_FORCE_WARP", L"1");
        else if (a.starts_with(L"--ui-snapshot="))
            snapshot = sx::Narrow(a.substr(14));
        else if (a.starts_with(L"--viewport-smoke="))
            viewportReport = sx::Narrow(a.substr(17));
        else if (a.starts_with(L"--mode-smoke="))
            modeReport = sx::Narrow(a.substr(13));
        else if (a.starts_with(L"--snapshot-frames="))
            snapshotFrames = std::clamp(_wtoi(a.substr(18).c_str()), 2, 2000);
        else if (a.starts_with(L"--mode="))
            startMode = std::clamp(_wtoi(a.substr(7).c_str()), 0, sf::Editor::modeCount - 1);
        else if (a.starts_with(L"--timeline-zoom="))
            timelineZoom = float(_wtof(a.substr(16).c_str()));
        else if (a.starts_with(L"--timeline-start="))
            timelineStart = _wtof(a.substr(17).c_str());
        else if (a.starts_with(L"--browser="))
            browserKind = _wtoi(a.substr(10).c_str());
        else if (a.starts_with(L"--palette=")) {
            palette = true;
            paletteQuery = sx::Narrow(a.substr(10));
        } else if (a.starts_with(L"--clip-menu="))
            clipMenu = _wtoi(a.substr(12).c_str());
        else if (a.starts_with(L"--select-clip="))
            selectClip = _wtoi(a.substr(14).c_str());
        else if (a == L"--compare")
            compare = true;
        else if (a.starts_with(L"--guides="))
            guides = _wtoi(a.substr(9).c_str());
        else if (a == L"--prerender")
            prerender = true;
        else if (a.starts_with(L"--source="))
            sourceMedia = sx::Narrow(a.substr(9));
        else if (a.starts_with(L"--time="))
            startTime = _wtof(a.substr(7).c_str());
        else if (a.starts_with(L"--view-zoom="))
            viewZoom = float(_wtof(a.substr(12).c_str()));
        else if (a.starts_with(L"--view="))
            view = sx::Narrow(a.substr(7));
        else if (a.starts_with(L"--recovery-dir="))
            recoveryDir = sx::Narrow(a.substr(15));
        else if (a.ends_with(L".sframe"))
            projectPath = sx::Narrow(a);
    }
#ifdef _WIN32
    LocalFree(argv);
#endif
    if(cli){wchar_t executable[32768];GetModuleFileNameW(nullptr,executable,32768);return sf::runCli(cliArguments,sx::Utf8Path(sx::Narrow(executable)).parent_path());}
    wchar_t executablePath[32768]{};
    GetModuleFileNameW(nullptr, executablePath, 32768);
    sf::Installer installer(sf::Installation::read(sx::Utf8Path(sx::Narrow(executablePath)).parent_path()));
    auto initialUpdateArguments = updateArguments;
    if (!projectPath.empty()) initialUpdateArguments.push_back(sx::PathText(std::filesystem::absolute(sx::Utf8Path(projectPath))));
    installer.setRelaunchArguments(std::move(initialUpdateArguments));
    if (checkUpdates) {
        auto result = installer.run({"check"});
        auto event = result.event;
        if (!result.error.empty()) event = {{"code", result.code}, {"error", result.error}};
        auto text = event.dump() + "\n";
        DWORD written = 0;
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text.data(), DWORD(text.size()), &written, nullptr);
        return result.code < 0 ? 1 : result.code;
    }
    // Transient hidden SDK/MCP invocations are not GUI startup attempts.
    if (!hidden || !installerReport.empty()) installer.beginStartup(!hidden && !mcp && !noUpdateCheck);
    // Resolve startup before loading documents or creating the interface: a broken new
    // version must still be able to hand off to rollback. No UI thread exists yet.
    while (installer.busy() && !installer.exitForRollback()) {
        installer.poll();
        Sleep(2);
    }
    if (installer.exitForRollback()) {
        if (!installerReport.empty()) {
            auto report = installer.state();
            report["application_version"] = sf::applicationVersion;
            report["updated_from"] = updatedFrom;
            std::ofstream output(sx::Utf8Path(installerReport), std::ios::binary);
            output << report.dump(2);
        }
        return 0;
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    MFStartup(MF_VERSION);
    HWND window = nullptr;
    std::thread input;
    std::atomic<bool> eof = false, stop = false;
    int exitCode = 0;
    try {
        wchar_t exe[32768];
        GetModuleFileNameW(nullptr, exe, 32768);
        auto root = sx::Utf8Path(sx::Narrow(exe)).parent_path();
        const auto &installation = installer.paths();
        auto configRoot = installation.managed ? installation.config : root;
        if (installation.managed)
            for (const auto &path : {installation.config, installation.data, installation.cache, installation.logs})
                std::filesystem::create_directories(path);
#ifdef _WIN32
        WNDCLASSEXW cls{sizeof(cls),
                        CS_CLASSDC,
                        proc,
                        0,
                        0,
                        GetModuleHandleW(nullptr),
                        nullptr,
                        LoadCursorW(nullptr, IDC_ARROW),
                        nullptr,
                        nullptr,
                        L"ShaderixFrameWindow",
                        nullptr};
        RegisterClassExW(&cls);
        ImGui_ImplWin32_EnableDpiAwareness();
        window = CreateWindowW(cls.lpszClassName, L"ShaderixFrame - Video Editing & VFX", WS_OVERLAPPEDWINDOW,
                               100, 70, 1600, 980, nullptr, nullptr, cls.hInstance, nullptr);
        if (!window)
            throw std::runtime_error("Window creation failed");
#else
        sf::platform::configureVulkan();
        if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER))throw std::runtime_error(std::string("SDL initialization: ")+SDL_GetError());
        sdlWindow=SDL_CreateWindow("ShaderixFrame - Video Editing & VFX",100,70,1600,980,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_HIDDEN|SDL_WINDOW_VULKAN);
        window=sdlWindow;
        if(!sdlWindow)throw std::runtime_error(std::string("Window creation: ")+SDL_GetError());
#endif
        DXGI_SWAP_CHAIN_DESC desc{};
        desc.BufferCount = 2;
        desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.OutputWindow = window;
        desc.SampleDesc.Count = 1;
        desc.Windowed = TRUE;
        desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        D3D_FEATURE_LEVEL level;
#ifdef _WIN32
        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            GetEnvironmentVariableW(L"SF_FORCE_WARP", nullptr, 0) ? D3D_DRIVER_TYPE_WARP
                                                                  : D3D_DRIVER_TYPE_HARDWARE,
            nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &desc, &swapChain, &device, &level, &context);
        if (FAILED(hr))
            sf::check(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0,
                                                    D3D11_SDK_VERSION, &desc, &swapChain, &device, &level,
                                                    &context),
                      "Window Direct3D");
#else
        sf::check(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&desc,&swapChain,&device,&level,&context),"Linux Vulkan window");
#endif
        target();
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        if (!hidden || !viewportReport.empty() || !modeReport.empty())
            io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
        std::string ini = sx::PathText((configRoot / L"workspace.ini"));
        if (!hidden && snapshot.empty())
            sf::migrateEnglishWorkspace(ini);
        io.IniFilename = !hidden && snapshot.empty() ? ini.c_str() : nullptr;
        // The workspace smoke keeps its own settings next to its report.
        if (!modeReport.empty()) {
            modeIni = modeReport + ".ini";
            io.IniFilename = modeIni.c_str();
        }
        sf::applyFrameTheme();
        sf::initializeUiPreferences(!hidden&&snapshot.empty()?configRoot/"ui-preferences.json":std::filesystem::path{},SF_WINDOW_DPI());
        if(!uiTheme.empty())cyui::setTheme(uiTheme.c_str());
        if(!uiDensity.empty())cyui::setDensity(uiDensity=="comfortable"?cyui::Density::comfortable:cyui::Density::compact);
        if(!uiLocale.empty())cyui::setLocale(uiLocale.c_str());
        io.ConfigDpiScaleViewports=true;
#ifdef _WIN32
        ImGui_ImplWin32_Init(window);
#else
        ImGui_ImplSDL2_InitForVulkan(sdlWindow);
#endif
        ImGui_ImplDX11_Init(device.Get(), context.Get());
#ifndef _WIN32
        // SDL's PlatformHandle is a window ID; DXVK requires SDL_Window*.
        static auto dxvkCreate=ImGui::GetPlatformIO().Renderer_CreateWindow;
        ImGui::GetPlatformIO().Renderer_CreateWindow=[](ImGuiViewport *vp){auto raw=vp->PlatformHandleRaw;vp->PlatformHandleRaw=viewportWindow(vp);dxvkCreate(vp);vp->PlatformHandleRaw=raw;};
#endif
        if (hidden && (!viewportReport.empty() || !modeReport.empty()))
            ImGui::GetPlatformIO().Platform_ShowWindow = [](ImGuiViewport *vp) {
#ifdef _WIN32
                ShowWindow(static_cast<HWND>(vp->PlatformHandle), SW_HIDE);
#else
                if(auto *w=viewportWindow(vp))SDL_HideWindow(w);
#endif
            };
        sf::Session session;
        if (!mcp && snapshot.empty())
            session.media.enableBackground(installation.cache / "audio");
        if (!recoveryDir.empty())
            session.recovery.configure(sx::Utf8Path(recoveryDir));
        else if (!hidden && snapshot.empty())
            session.recovery.configure(installation.managed ? installation.data / "recovery" : root / "recovery");
        session.renderer.initialize(device.Get(), context.Get());
        session.renderer.library.scan(root);
        if (!projectPath.empty())
            session.project = sf::Project::load(projectPath);
        else if (std::filesystem::exists(root / "examples/FirstLight.sframe"))
            session.project = sf::Project::load(sx::PathText((root / "examples/FirstLight.sframe")));
        session.projectPath =
            projectPath.empty() ? ""
                                : sx::PathText(std::filesystem::absolute(sx::Utf8Path(projectPath)));
        if (projectPath.empty())
            session.time = 2;
        if (startTime >= 0)
            session.time = std::min(startTime, session.project.duration);
        if (!session.project.tracks.empty() && !session.project.tracks.front().clips.empty())
            session.selectClip(session.project.tracks.front().clips.front().id);
        for (auto &t : session.project.tracks)
            for (auto &c : t.clips)
                for (auto &e : c.effects)
                    if (e.code.empty() && e.graph.IsNull())
                        if (auto *d = session.renderer.library.find(e.id))
                            e.code = d->code;
        sf::Editor ui(session, root, configRoot);
        ui.closeApproved = [] { closing = true; };
        ui.checkForUpdates = [&] {
            auto arguments = updateArguments;
            if (!session.projectPath.empty()) arguments.push_back(session.projectPath);
            installer.setRelaunchArguments(std::move(arguments));
            if (!installer.showUpdateWindow()) cyui::notify(installer.status().c_str(), cyui::Tone::warning);
        };
        editor = &ui;
        if (!modeReport.empty())
            ui.setPanelSettingsFile(sx::Utf8Path(modeReport + ".panels.json"));
        if (startMode >= 0)
            ui.setMode(sf::Editor::Mode(startMode));
        if (timelineZoom > 0)
            ui.setTimelineView(timelineZoom, timelineStart);
        if (viewZoom > 0)
            ui.setCompositionPixelZoom(viewZoom / 100);

        auto automationOptions=sf::AutomationOptions::load(sx::Utf8Path(automationConfig),
            installation.managed ? installation.config / "Assistant" : std::filesystem::path{});
        automationOptions.applicationDirectory = root;
        if(!accessProfile.empty()) {
            automationOptions.accessProfile=sf::AutomationOptions::parseProfile(accessProfile);
            automationOptions.explicitProfile=true;
        }
        auto automation=std::make_shared<sf::Automation>(session,automationOptions);
        automation->allowChanges(allowChanges || (mcp && !automationOptions.explicitProfile));
        if(mcp && !automationOptions.explicitProfile)automation->confirmDiscard(true);
        auto uiAutomation=std::make_unique<sf::UiAutomation>(*automation,ui);
        auto assistant=std::make_unique<sf::Assistant>(*automation,automationOptions);
        ui.assistantPanel=[&]{assistant->draw();};
        if(assistantVisible)ui.showAssistant();
        if(httpMcp)automation->startHttp(0,sx::Utf8Path(connectionInfo));
        if (mcp) {
            input = std::thread([&,automation] {
                try{automation->serveStdio(compactMcp);}catch(...){stop=true;}
                eof = true;
            });
        }
#ifdef _WIN32
        if (!hidden) ShowWindow(window, SW_SHOW);
        UpdateWindow(window);
        DragAcceptFiles(window, TRUE);
#else
        if(!hidden)SDL_ShowWindow(sdlWindow);
        SDL_EventState(SDL_DROPFILE,SDL_ENABLE);
#endif
        int frames = 0;
        int ticks = 0;
        std::string installerState, installerNotice;
        while (!closing) {
#ifdef _WIN32
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT)
                    closing = true;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
#else
            if(linuxCloseRequested){linuxCloseRequested=0;closeRequested=true;}
            SDL_Event event;
            while(SDL_PollEvent(&event)){
                ImGui_ImplSDL2_ProcessEvent(&event);
                if(event.type==SDL_QUIT)closeRequested=true;
                if(event.type==SDL_WINDOWEVENT&&event.window.windowID==SDL_GetWindowID(sdlWindow)){
                    if(event.window.event==SDL_WINDOWEVENT_CLOSE)closeRequested=true;
                    if(event.window.event==SDL_WINDOWEVENT_SIZE_CHANGED){int w,h;SDL_GetWindowSize(sdlWindow,&w,&h);if(w>0&&h>0){pendingWidth=w;pendingHeight=h;}}
                }
                if(event.type==SDL_DROPFILE){if(editor)editor->drop(event.drop.file);SDL_free(event.drop.file);}
            }
#endif
            if (closeRequested) {
                closeRequested = false;
                ui.requestClose();
            }
            installer.poll();
            if (installer.exitForRollback()) closing = true;
            if (!installerReport.empty()) {
                auto report = installer.state();
                report["application_version"] = sf::applicationVersion;
                report["updated_from"] = updatedFrom;
                auto text = report.dump(2);
                if (text != installerState) {
                    std::ofstream output(sx::Utf8Path(installerReport), std::ios::binary);
                    output << text;
                    installerState = std::move(text);
                }
            }
            if (!hidden && installer.status() != installerNotice && !installer.busy()) {
                installerNotice = installer.status();
                if (installation.managed || installation.repairRequired)
                    cyui::notify(installerNotice.c_str(), cyui::Tone::info);
            }
            if (closing)
                break;
            automation->pump();assistant->poll();
            if(mcp&&eof)closing=true;
            if (pendingWidth && pendingHeight) {
                context->OMSetRenderTargets(0, nullptr, nullptr);
                backTarget.Reset();
                sf::check(swapChain->ResizeBuffers(0, pendingWidth, pendingHeight, DXGI_FORMAT_UNKNOWN, 0),
                          "Redimensionnement");
                pendingWidth = pendingHeight = 0;
                target();
            }
            ImGui_ImplDX11_NewFrame();
#ifdef _WIN32
            ImGui_ImplWin32_NewFrame();
#else
            ImGui_ImplSDL2_NewFrame();
#endif
            cyui::applyDpi(uiScale>0?uiScale:SF_WINDOW_DPI());
            uiAutomation->beforeFrame();
            ImGui::NewFrame();
            ui.draw();
            ++ticks;
            if(ticks==2&&assistantVisible)ui.showAssistant();
            // After the first frames, when the workspace mode has set its panels.
            if (ticks == 2 && selectClip >= 0)
                ui.selectClipAt(selectClip);
            if (ticks == 10 && clipMenu >= 0)
                ui.openClipMenuAt(clipMenu);
            if (ticks == 3 && browserKind >= 0)
                ui.setBrowserKind(browserKind);
            if (ticks == 10 && palette)
                ui.openPalette(paletteQuery);
            if (ticks == 3 && guides)
                ui.setGuides(guides & 7, guides >> 3);
            if (ticks == 20 && compare) {
                ui.takeSnapshot();
                ui.setWipe(.42f);
            }
            if (ticks == 3 && prerender)
                ui.startRenderCache();
            if (ticks == 3 && !sourceMedia.empty())
                ui.openSource(sx::PathText(std::filesystem::absolute(sx::Utf8Path(sourceMedia))));
            if (ticks == 3 && (view == "manual" || !manualTopic.empty() || !helpReport.empty())) {
                sf::HelpDocumentation::State state;
                if (!helpMedia.empty()) state.emplace_back("media", helpMedia);
                if (!helpNote.empty()) state.emplace_back("note", helpNote);
                if (!helpReport.empty()) {
                    sf::Json report = sf::Json::Object();
                    auto url = ui.helpUrl(manualTopic.empty() ? "welcome" : manualTopic,
                                          manualLanguage.empty() ? "en" : manualLanguage, helpAnchor, state);
                    report["url"] = url;
                    report["error"] = ui.documentation().error();
                    std::ofstream stream(sx::Utf8Path(helpReport), std::ios::binary);
                    stream << report.Dump(2);
                    if (!stream || url.empty()) exitCode = 1;
                    closing = true;
                } else if (!hidden) ui.showManual(manualTopic, manualLanguage, helpAnchor, state);
            }
            if (ticks == 3 && !view.empty() && view != "manual") {
                if (view == "clip")
                    ui.showClipEditor();
                if (view == "grading")
                    ui.showGrading();
                const char *panel = view == "layers"       ? "Layer Graph"
                                    : view == "graph"      ? "Shader Graph"
                                    : view == "grading"    ? "Color Grading"
                                    : view == "scopes"     ? "Video Scopes"
                                    : view == "hlsl"       ? "HLSL"
                                    : view == "audio"      ? "Mixer & Audio Graph"
                                    : view == "dsp"        ? "DSP Graph"
                                    : view == "motion"     ? "Motion Design"
                                    : view == "library"    ? "Shaderixel Library"
                                    : view == "clip"       ? "Clip Editor"
                                    : view == "animations" ? "Animation"
                                    : view == "plugins"    ? "Plugins & MCP"
                                    : view == "assistant"  ? "Assistant"
                                    : view == "exports"    ? "Exports"
                                    : view == "markers"    ? "Markers"
                                    : view == "history"    ? "History"
                                    : view == "subtitles"  ? "Subtitles"
                                    : view == "angles"     ? "Camera Angles"
                                    : view == "shortcuts"  ? "Keyboard Shortcuts"
                                    : view == "track-effects" ? "Track Effects"
                                    : view == "track-graph" ? "Track Graph"
                                    : view == "effects-browser" ? "Effects Browser"
                                                           : "Timeline";
                ui.openPanel(panel);
                ImGui::SetWindowFocus(panel);
                if (view == "dsp")
                    ui.showDspGraph();
            }
            // Workspace smoke: Composition detached to its own native window, then two rounds of the six
            // modes. Each mode must show a docked timeline and keep the detached window where it is.
            if (!modeReport.empty()) {
                if (ticks == 2) {
                    sf::Json start = sf::Json::Object();
                    start["storedAtStart"] = ui.storedModeLayouts();
                    modeResults.Push(start);
                }
                if (ticks == 3) {
                    ImGui::SetWindowDock(ImGui::FindWindowByName("Composition"), 0, ImGuiCond_Always);
                    ImGui::SetWindowPos("Composition", {1760, 100}, ImGuiCond_Always);
                    ImGui::SetWindowSize("Composition", {600, 400}, ImGuiCond_Always);
                }
                if (ticks >= 12 && ticks < 12 + 6 * 12 && (ticks - 12) % 6 == 5) {
                    auto *timeline = ImGui::FindWindowByName("Timeline");
                    auto *composition = ImGui::FindWindowByName("Composition");
                    bool docked = timeline && timeline->Active && timeline->DockIsActive;
                    bool detached = !composition || !composition->Active ||
                                    (!composition->DockIsActive && composition->Viewport != ImGui::GetMainViewport());
                    sf::Json visit = sf::Json::Object();
                    visit["mode"] = int(ui.currentMode());
                    visit["timelineDocked"] = docked;
                    visit["compositionDetached"] = detached;
                    modeResults.Push(visit);
                    modeFailure = modeFailure || !docked || !detached;
                }
                if (ticks >= 12 && ticks < 12 + 6 * 12 && (ticks - 12) % 6 == 0)
                    ui.setMode(sf::Editor::Mode(((ticks - 12) / 6 + 1) % sf::Editor::modeCount));
                if (ticks == 12 + 6 * 12 + 2) {
                    sf::Json report = sf::Json::Object();
                    report["visits"] = modeResults;
                    report["storedLayouts"] = ui.storedModeLayouts();
                    report["ok"] = !modeFailure && ui.storedModeLayouts() >= sf::Editor::modeCount - 1;
                    std::ofstream f(sx::Utf8Path(modeReport), std::ios::binary);
                    f << report.Dump(2);
                    if (!f || !report["ok"].B())
                        exitCode = 1;
                    closing = true;
                }
            }
            if (!viewportReport.empty() && ticks == 3 && view != "clip") {
                auto *composition = ImGui::FindWindowByName("Composition");
                ImGui::SetWindowDock(composition, 0, ImGuiCond_Always);
                ImGui::SetWindowPos("Composition", {1760, 100}, ImGuiCond_Always);
                ImGui::SetWindowSize("Composition", {600, 400}, ImGuiCond_Always);
            }
            cyui::renderNotifications();
            ImGui::Render();
            uiAutomation->afterFrame();
            float bg[] = {.05f, .06f, .075f, 1};
            auto *rt = backTarget.Get();
            context->OMSetRenderTargets(1, &rt, nullptr);
            context->ClearRenderTargetView(rt, bg);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            if (!snapshot.empty() && frames < snapshotFrames && snapshotFrames > 10)
                Sleep(25); // background thumbnails get time to arrive before the capture
            if (!snapshot.empty() && ++frames == snapshotFrames) {
                capture(snapshot);
                closing = true;
            }
            if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
                ImGui::UpdatePlatformWindows();
                ImGui::RenderPlatformWindowsDefault();
            }
            if (!viewportReport.empty()) {
                auto &platform = ImGui::GetPlatformIO();
                if (ticks >= 8 && ticks < 14)
                    for (int i = 1; i < platform.Viewports.Size; ++i) {
                        auto *vp = platform.Viewports[i];
                        viewportRendered |= SF_VIEWPORT_EXISTS(vp) &&
                                            vp->RendererUserData && vp->DrawData &&
                                            vp->DrawData->TotalVtxCount > 0;
                    }
                if (ticks == 14)
                    for (int i = 1; i < platform.Viewports.Size; ++i)
#ifdef _WIN32
                        SendMessageW(static_cast<HWND>(platform.Viewports[i]->PlatformHandle), WM_CLOSE, 0, 0);
#else
                        platform.Viewports[i]->PlatformRequestClose=true;
#endif
                if (ticks == 20) {
                    unsigned live = 0;
                    for (int i = 1; i < platform.Viewports.Size; ++i)
                        live += SF_VIEWPORT_EXISTS(platform.Viewports[i]) ? 1 : 0;
                    viewportClosed = live == 0 && !closing;
                    sf::Json report = sf::Json::Object();
                    report["nativeWindowRendered"] = viewportRendered;
                    report["secondaryClosePreservesMain"] = viewportClosed;
                    report["remainingViewports"] = platform.Viewports.Size;
                    report["liveSecondaryWindows"] = live;
                    report["mainCloseRequested"] = closing;
                    report["compositionVisible"] = ImGui::FindWindowByName("Composition")->Active;
                    std::ofstream f(sx::Utf8Path(viewportReport), std::ios::binary);
                    f << report.Dump(2);
                    if (!f || !viewportRendered || !viewportClosed)
                        exitCode = 1;
                    closing = true;
                }
            }
            swapChain->Present(hidden ? 0 : 1, 0);
            installer.markInitialized();
            if (ticks == 2 && !updatedFrom.empty() && !hidden)
                cyui::notify((std::string("Updated from ") + updatedFrom + " to " + sf::applicationVersion).c_str(), cyui::Tone::success);
            if (hidden)
                Sleep(10);
        }
        // Stop callers before destroying the session or the ImGui context.
        automation->stop();assistant.reset();ui.assistantPanel={};uiAutomation.reset();
        // Finish cancellation and release worker COM/GPU objects before runtime shutdown.
        session.exports.shutdown();
        session.syncPluginEditors(true);
        if (session.dirty || ui.hasClipDrafts())
            session.recovery.capture(ui.projectWithClipDrafts(), session.projectPath, session.time);
        else
            session.recovery.clear();
        editor = nullptr;
        stop = true;
        if (input.joinable()) {
#ifdef _WIN32
            CancelSynchronousIo(input.native_handle());
#else
            sfCancelStdio();
#endif
            input.join();
        }
        ImGui::DestroyPlatformWindows();
        ImGui_ImplDX11_Shutdown();
#ifdef _WIN32
        ImGui_ImplWin32_Shutdown();
#else
        ImGui_ImplSDL2_Shutdown();
#endif
        ImGui::DestroyContext();
    } catch (const std::exception &e) {
        exitCode = 1;
        std::ofstream log(installer.paths().managed ? installer.paths().logs / "shaderixframe-error.log"
                                                   : std::filesystem::path("shaderixframe-error.log"), std::ios::binary);
        log << e.what();
        if (!hidden && !mcp)
#ifdef _WIN32
            MessageBoxW(window, sx::Widen(e.what()).c_str(), L"ShaderixFrame", MB_ICONERROR);
#else
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"ShaderixFrame",e.what(),sdlWindow);
#endif
        stop = true;
        if (input.joinable()) {
#ifdef _WIN32
            CancelSynchronousIo(input.native_handle());
#else
            sfCancelStdio();
#endif
            input.join();
        }
    }
    backTarget.Reset();
    swapChain.Reset();
    context.Reset();
    device.Reset();
#ifdef _WIN32
    if (window) DestroyWindow(window);
#else
    if(sdlWindow)SDL_DestroyWindow(sdlWindow);
    SDL_Quit();
#endif
    MFShutdown();
    CoUninitialize();
    return exitCode;
}
