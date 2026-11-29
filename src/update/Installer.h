#pragma once
#include <cymcp/process.hpp>
#include <future>
#include <windows.h>

namespace sf {
struct Installation {
    std::filesystem::path root, config, data, cache, logs;
    bool managed = false, portable = false, repairRequired = false;
    std::string error;
    static Installation read(const std::filesystem::path &);
};
struct InstallerResult {
    int code = -1;
    cymcp::Json event = cymcp::Json::object();
    std::string error;
    bool ok() const { return error.empty() && (code == 0 || code == 100 || code == 102 || code == 103); }
};
// One process adapter. Release selection, downloads, signatures and rollback belong to CyInstaller.
class Installer {
    Installation installation;
    cymcp::Cancellation cancellation;
    std::future<InstallerResult> worker;
    std::string command, message;
    std::vector<std::string> relaunchArguments;
    HANDLE windowProcess = nullptr;
    bool initialized = false, startupDone = false, confirmed = false, autoCheck = true;
    bool rollbackExit = false;
    int startupCode = -1;
    void start(const std::string &, bool automatic = false);
    bool launchWindow(const std::string &);

  public:
    explicit Installer(Installation);
    ~Installer();
    Installer(const Installer &) = delete;
    Installer &operator=(const Installer &) = delete;
    const Installation &paths() const { return installation; }
    InstallerResult run(const std::vector<std::string> &) const;
    static InstallerResult parseResult(int, const std::vector<std::string> &);
    void beginStartup(bool automaticChecks = true);
    void setRelaunchArguments(std::vector<std::string> arguments) { relaunchArguments = std::move(arguments); }
    void markInitialized() { initialized = true; }
    void poll();
    bool showUpdateWindow();
    bool busy() const;
    bool exitForRollback() const { return rollbackExit; }
    const std::string &status() const { return message; }
    cymcp::Json state() const;
};
} // namespace sf
