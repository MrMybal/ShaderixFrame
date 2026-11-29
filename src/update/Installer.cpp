#include "update/Installer.h"
#include "core/Common.h"
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <utility>
#include "platform/Executables.h"
#ifdef _WIN32
#include <tlhelp32.h>
#endif

namespace sf {
namespace {
using J = cymcp::Json;
std::wstring quote(const std::wstring &value) {
    std::wstring result = L"\"";
    size_t slashes = 0;
    for (auto c : value) {
        if (c == L'\\') { ++slashes; continue; }
        result.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        result += c;
    }
    result.append(slashes * 2, L'\\');
    return result + L'"';
}
J readRecord(const std::filesystem::path &path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Cannot read the CyInstaller installation record");
    std::string text(65537, '\0');
    stream.read(text.data(), text.size());
    text.resize(size_t(stream.gcount()));
    if (text.size() > 65536) throw std::runtime_error("CyInstaller installation record exceeds 64 KiB");
    return cymcp::parse_json(text, 65536);
}
#ifdef _WIN32
HANDLE relocatedChild(HANDLE parent) {
    FILETIME created{}, exited{}, kernel{}, user{};
    if (!GetProcessTimes(parent, &created, &exited, &kernel, &user)) return nullptr;
    auto stamp = [](FILETIME value) { return (uint64_t(value.dwHighDateTime) << 32) | value.dwLowDateTime; };
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return nullptr;
    PROCESSENTRY32W entry{sizeof(entry)};
    HANDLE child = nullptr;
    for (BOOL more = Process32FirstW(snapshot, &entry); more; more = Process32NextW(snapshot, &entry)) {
        if (entry.th32ParentProcessID != GetProcessId(parent) || _wcsicmp(entry.szExeFile, L"cyinstall-ui.exe")) continue;
        HANDLE candidate = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
        FILETIME born{}, end{}, k{}, u{};
        if (candidate && GetProcessTimes(candidate, &born, &end, &k, &u) &&
            stamp(born) >= stamp(created) && stamp(born) <= stamp(exited)) { child = candidate; break; }
        if (candidate) CloseHandle(candidate);
    }
    CloseHandle(snapshot);
    return child;
}
#else
HANDLE relocatedChild(HANDLE) { return nullptr; }
#endif
}
Installation Installation::read(const std::filesystem::path &root) {
    Installation result;
    result.root = std::filesystem::absolute(root).lexically_normal();
    result.config = result.data = result.logs = result.root;
    result.cache = result.root / "cache";
    auto engine = result.root / "_cyinstall";
    if (!std::filesystem::exists(engine)) return result;
    result.repairRequired = true;
    try {
        const auto canonicalRoot = std::filesystem::weakly_canonical(result.root);
        auto localPath = [&](const std::filesystem::path &path) {
            const auto resolved = std::filesystem::weakly_canonical(result.root / path);
            const auto relative = resolved.lexically_relative(canonicalRoot);
            if (relative.empty() || relative.is_absolute() || *relative.begin() == "..")
                throw std::runtime_error("CyInstaller portable path escapes this application folder");
            return resolved;
        };
        // A moved portable must use its own engine, never a linked copy's updater.
        localPath("_cyinstall");
        auto record = readRecord(engine / "app-install.json");
        if (record.value("schema_version", 0) != 1 ||
            record.value("app_id", "") != "mrmybal.shaderixframe")
            throw std::runtime_error("CyInstaller installation record does not identify this ShaderixFrame installation");
        result.portable = record.value("portable", false);
        if (std::filesystem::exists(engine / "portable.json") != result.portable)
            throw std::runtime_error("CyInstaller portable marker and installation record disagree");
        if (result.portable) {
            const auto marker = readRecord(engine / "portable.json");
            if (marker.value("portable_format", 0) != 1 || marker.value("app_id", "") != "mrmybal.shaderixframe" ||
                record.at("install_dir") != ".")
                throw std::runtime_error("Invalid CyInstaller portable identity or relative installation root");
        } else if (!std::filesystem::equivalent(std::filesystem::u8path(record.at("install_dir").get<std::string>()), result.root)) {
            throw std::runtime_error("CyInstaller installation record identifies a different installation");
        }
        for (auto [key, path] : {std::pair{"config", &result.config}, {"data", &result.data},
                                {"cache", &result.cache}, {"logs", &result.logs}}) {
            if (result.portable) {
                const auto text = record.at("paths").at(key).get<std::string>();
                const auto relative = std::filesystem::u8path(text);
                if (relative.empty() || relative.is_absolute() || text.find_first_of("\\:") != std::string::npos)
                    throw std::runtime_error("CyInstaller portable data paths must be relative");
                for (const auto &part : relative) if (part == ".." || part == ".")
                    throw std::runtime_error("Invalid portable data path");
                *path = localPath(relative);
                auto first = relative.begin()->string();
                std::transform(first.begin(), first.end(), first.begin(), [](unsigned char c) { return char(std::tolower(c)); });
                if (*path == canonicalRoot || first == "_cyinstall" || first == "_hooks" ||
                    first == "cyinstallerupdate" || first == "cyinstallerupdate.exe")
                    throw std::runtime_error("Portable data cannot replace application or engine files");
            } else {
#ifdef _WIN32
                *path = std::filesystem::u8path(record.at("paths").at(key).get<std::string>());
                if (!path->is_absolute()) throw std::runtime_error("CyInstaller data paths must be absolute");
#else
                // Keep ShaderixFrame's established XDG layout for .run and .deb.
                // A .deb receipt deliberately has no per-user paths under /opt.
                const auto userHome = std::getenv("HOME");
                if (!userHome || !*userHome || !std::filesystem::path(userHome).is_absolute())
                    throw std::runtime_error("A user home is required for ShaderixFrame configuration");
                const char *variable = std::string(key) == "config" ? "XDG_CONFIG_HOME" :
                    std::string(key) == "data" ? "XDG_DATA_HOME" : std::string(key) == "cache" ? "XDG_CACHE_HOME" : "XDG_STATE_HOME";
                const char *fallback = std::string(key) == "config" ? ".config" :
                    std::string(key) == "data" ? ".local/share" : std::string(key) == "cache" ? ".cache" : ".local/state";
                const auto value = std::getenv(variable);
                const auto base = value && *value && std::filesystem::path(value).is_absolute() ?
                    std::filesystem::path(value) : std::filesystem::path(userHome) / fallback;
                *path = base / "ShaderixFrame";
                if (std::string(key) == "logs") *path /= "logs";
#endif
            }
        }
        result.managed = true;
        if (!std::filesystem::is_regular_file(engine / SF_INSTALL_ENGINE) ||
            !std::filesystem::is_regular_file(engine / SF_INSTALL_UI))
            throw std::runtime_error("The installed CyInstaller engine is incomplete");
        localPath(std::filesystem::path("_cyinstall") / SF_INSTALL_ENGINE);
        localPath(std::filesystem::path("_cyinstall") / SF_INSTALL_UI);
        result.repairRequired = false;
    } catch (const std::exception &error) {
        result.error = std::string(error.what()) + ". Repair this installation with its trusted setup.";
    }
    return result;
}
Installer::Installer(Installation paths) : installation(std::move(paths)) {
    message = installation.repairRequired ? installation.error
              : installation.managed ? "CyInstaller is ready"
              : "This development or legacy portable copy is not managed by CyInstaller. Use a setup or a managed portable release.";
}
Installer::~Installer() {
    cancellation.cancel();
    if (worker.valid()) worker.wait();
    if (windowProcess) CloseHandle(windowProcess); // The detached engine continues after the app exits.
}
InstallerResult Installer::parseResult(int code, const std::vector<std::string> &lines) {
    InstallerResult result;
    result.code = code;
    for (const auto &line : lines) {
        auto event = J::parse(line, nullptr, false);
        if (event.is_object() && event.value("type", "") == "result") result.event = std::move(event);
    }
    if (result.event.empty()) result.error = "CyInstaller returned no result event";
    else if (!result.event.contains("code") || result.event.at("code") != code)
        result.error = "CyInstaller returned an inconsistent result code";
    else if (code != 0 && code != 100 && code != 102 && code != 103)
        result.error = result.event.value("message", result.event.dump());
    return result;
}
InstallerResult Installer::run(const std::vector<std::string> &arguments) const {
    if (!installation.managed || installation.repairRequired) return {-1, J::object(), message};
    try {
        cymcp::ProcessOptions options;
        options.executable = installation.root / "_cyinstall" / SF_INSTALL_ENGINE;
        options.cwd = options.executable.parent_path();
        options.arguments = {"--json"};
        options.arguments.insert(options.arguments.end(), arguments.begin(), arguments.end());
        options.max_line_bytes = 1024 * 1024;
        options.max_queue_bytes = 4 * 1024 * 1024;
        auto cancel = cancellation.child();
        cancel.deadline = cymcp::Clock::now() + std::chrono::seconds(45);
        cymcp::Process process(options);
        process.close_input();
        cymcp::ProcessLine line;
        std::vector<std::string> results;
        size_t bytes = 0;
        while (process.next(line, cancel)) {
            bytes += line.text.size();
            if (bytes > 4 * 1024 * 1024) throw std::runtime_error("CyInstaller output exceeds 4 MiB");
            if (!line.stderr_stream) results.push_back(std::move(line.text));
        }
        return parseResult(process.wait(cancel), results);
    } catch (const std::exception &error) {
        return {-1, J::object(), cymcp::redact_error_message(error.what())};
    }
}
bool Installer::busy() const { return worker.valid() || windowProcess; }
void Installer::start(const std::string &name, bool automatic) {
    command = name;
    message = "CyInstaller: " + name;
    worker = std::async(std::launch::async, [this, name, automatic] {
        auto args = std::vector<std::string>{name};
        if (automatic) args.push_back("--auto");
        return run(args);
    });
}
void Installer::beginStartup(bool automaticChecks) {
    autoCheck = automaticChecks;
    if (installation.managed && !installation.repairRequired && !busy()) start("startup");
}
bool Installer::launchWindow(const std::string &action) {
    if (busy() || !installation.managed || installation.repairRequired) return false;
    const auto executable = installation.root / "_cyinstall" / SF_INSTALL_UI;
    std::wstring line = quote(sx::PathWide(executable)) + L" " +
                        (action == "startup" ? L"startup" : L"update ui") +
                        L" --wait-pid " + std::to_wstring(GetCurrentProcessId()) + L" --relaunch";
    std::wstring arguments;
    for (const auto &argument : relaunchArguments) {
        if (!arguments.empty()) arguments += L" ";
        arguments += quote(sx::Widen(argument));
    }
    if (!arguments.empty()) line += L" --relaunch-args " + quote(arguments);
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    DWORD flags = CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP | CREATE_BREAKAWAY_FROM_JOB;
    auto create = [&] {
        return CreateProcessW(executable.c_str(), line.data(), nullptr, nullptr, FALSE, flags,
                              nullptr, executable.parent_path().c_str(), &startup, &process);
    };
    if (!create()) {
        flags &= ~CREATE_BREAKAWAY_FROM_JOB;
        if (!create()) { message = "Could not open CyInstaller. Repair the installation or retry."; return false; }
    }
    CloseHandle(process.hThread);
    windowProcess = process.hProcess;
    return true;
}
bool Installer::showUpdateWindow() {
    if (busy()) { message = "CyInstaller is already checking or showing an update window"; return false; }
    return launchWindow("update");
}
void Installer::poll() {
    if (windowProcess && WaitForSingleObject(windowProcess, 0) == WAIT_OBJECT_0) {
        // CyInstaller relaunches its UI outside program files, then its launcher exits.
        // Keep tracking that actual child, without scanning unrelated process names.
        if (auto child = relocatedChild(windowProcess)) {
            CloseHandle(windowProcess);
            windowProcess = child;
        } else {
        DWORD code = 1;
        GetExitCodeProcess(windowProcess, &code);
        CloseHandle(windowProcess);
        windowProcess = nullptr;
        message = code == 6 ? "Update postponed" : code == 0 ? "CyInstaller window closed"
                  : "CyInstaller could not complete the operation; reopen its window to retry";
        }
    }
    if (worker.valid() && worker.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto result = worker.get();
        auto finished = std::exchange(command, std::string{});
        if (!result.ok()) { message = "CyInstaller: " + result.error; return; }
        message = result.event.value("message", result.event.value("status", "CyInstaller finished"));
        if (finished == "startup") {
            startupCode = result.code;
            if (result.code == 103) {
                if (launchWindow("startup")) rollbackExit = true;
                return;
            }
            startupDone = result.code == 0;
        } else if (finished == "confirm") {
            confirmed = result.code == 0;
            if (confirmed && autoCheck) start("check", true);
        } else if (finished == "check" && (result.code == 100 || result.code == 102)) {
            message = "An update is available. Choose Help > Check for Updates.";
        }
    }
    if (startupDone && initialized && !confirmed && !busy()) {
        startupDone = false;
        start("confirm"); // No retry loop when confirmation fails.
    }
}
cymcp::Json Installer::state() const {
    return {{"managed", installation.managed}, {"portable", installation.portable}, {"repair_required", installation.repairRequired},
            {"window_pid", windowProcess ? GetProcessId(windowProcess) : 0},
            {"busy", busy()}, {"startup_code", startupCode}, {"confirmed", confirmed},
            {"rollback_exit", rollbackExit}, {"message", message},
            {"config", cymcp::path_utf8(installation.config)}, {"data", cymcp::path_utf8(installation.data)}};
}
} // namespace sf
