#include "update/Installer.h"
#include <iostream>
#include <stdexcept>
#include <fstream>
#include <chrono>

int main() {
    auto require = [](bool value) { if (!value) throw std::runtime_error("CyInstaller adapter assertion failed"); };
    try {
        using sf::Installer;
        require(!Installer::parseResult(0, {"diagnostic text", R"({"type":"progress","code":0})"}).ok());
        require(!Installer::parseResult(100, {R"({"type":"result","code":0})"}).ok());
        auto latest = Installer::parseResult(100, {R"({"type":"result","code":0})",
            R"({"type":"progress"})", R"({"type":"result","code":100,"latest_version":"2.0.0"})"});
        require(latest.ok() && latest.event.at("latest_version") == "2.0.0");
        auto offline = Installer::parseResult(5, {R"({"type":"result","code":5,"message":"offline without cache"})"});
        require(!offline.ok() && offline.error == "offline without cache");
        require(Installer::parseResult(102, {R"({"type":"result","code":102})"}).ok());
        require(Installer::parseResult(103, {R"({"type":"result","code":103})"}).ok());
        namespace fs = std::filesystem;
        using J = cymcp::Json;
        const auto temporary = fs::temp_directory_path() / ("shaderixframe-installer-" +
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        fs::create_directories(temporary);
        struct Cleanup { fs::path path; ~Cleanup() { std::error_code ec; fs::remove_all(path, ec); } } cleanup{temporary};
        auto app = temporary / "portable original";
        auto engine = app / "_cyinstall";
        fs::create_directories(engine);
#ifdef _WIN32
        const char *cli = "cyinstall.exe", *ui = "cyinstall-ui.exe";
#else
        const char *cli = "cyinstall", *ui = "cyinstall-ui";
#endif
        std::ofstream(engine / cli).put('x'); std::ofstream(engine / ui).put('x');
        auto write = [](const fs::path &file, const J &value) { std::ofstream(file) << value.dump(); };
        J paths = {{"config", "UserData/config"}, {"data", "UserData/data"},
                   {"cache", "UserData/cache"}, {"logs", "UserData/logs"}};
        J record = {{"schema_version", 1}, {"app_id", "mrmybal.shaderixframe"},
                    {"portable", true}, {"install_dir", "."}, {"paths", paths}};
        write(engine / "app-install.json", record);
        write(engine / "portable.json", {{"portable_format", 1}, {"app_id", "mrmybal.shaderixframe"}});
        auto original = sf::Installation::read(app);
        require(original.managed && original.portable && !original.repairRequired);
        require(original.config == fs::weakly_canonical(app / "UserData/config"));
        fs::create_directories(original.config);
        std::ofstream(original.config / "kept.txt") << "user setting";
        const auto moved = temporary / "portable moved";
        fs::rename(app, moved); app = moved; engine = app / "_cyinstall";
        auto relocated = sf::Installation::read(app);
        require(relocated.managed && !relocated.repairRequired &&
                relocated.config == fs::weakly_canonical(app / "UserData/config"));
        require(fs::is_regular_file(relocated.config / "kept.txt"));
        for (const auto &bad : {"../another-copy", "_CYINSTALL/state", "."}) {
            auto invalid = record; invalid["paths"]["config"] = bad;
            write(engine / "app-install.json", invalid);
            require(sf::Installation::read(app).repairRequired);
        }
        write(engine / "app-install.json", record);
        write(engine / "portable.json", {{"portable_format", 1}, {"app_id", "another.application"}});
        require(sf::Installation::read(app).repairRequired);
        write(engine / "portable.json", {{"portable_format", 1}, {"app_id", "mrmybal.shaderixframe"}});
        const auto outside = temporary / "another-copy";
        fs::create_directories(outside);
        std::error_code linkError;
        fs::create_directory_symlink(outside, app / "redirected", linkError);
        if (!linkError) {
            auto invalid = record; invalid["paths"]["data"] = "redirected";
            write(engine / "app-install.json", invalid);
            require(sf::Installation::read(app).repairRequired);
        }
        fs::remove(engine / "portable.json");
        auto installed = record; installed.erase("portable");
        installed["install_dir"] = cymcp::path_utf8(app);
        for (auto key : {"config", "data", "cache", "logs"})
            installed["paths"][key] = cymcp::path_utf8(temporary / key);
        write(engine / "app-install.json", installed);
        require(sf::Installation::read(app).managed && !sf::Installation::read(app).repairRequired);
#ifndef _WIN32
        installed["package"] = {{"type", "deb"}, {"name", "shaderixframe"}};
        installed["paths"] = J::object(); write(engine / "app-install.json", installed);
        const auto deb = sf::Installation::read(app);
        require(deb.managed && !deb.repairRequired && deb.config.is_absolute() &&
                deb.config.string().find("/etc/") != 0);
#endif
        std::cout << "Portable identity, relative paths, move preservation, escape refusal and installed paths passed\n";
        std::cout << "CyInstaller: final result, errors, no-result refusal, code consistency and 100/102/103 passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
