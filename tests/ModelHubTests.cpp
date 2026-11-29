// SPDX-License-Identifier: AGPL-3.0-only
#include "ai/ModelHub.h"
#include <cymcp/chat_ui.hpp>
#include <fstream>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;
using J = cymcp::Json;
void check(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }
template<class Predicate> void until(Predicate predicate) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while (!predicate()) {
        if (std::chrono::steady_clock::now() >= deadline) throw std::runtime_error("Timed out waiting for application worker");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}
void idle(sf::ModelHub &hub) { until([&] { hub.poll(); return !hub.state().busy; }); }
template<class T> void append(std::string &s, T value) { s.append(reinterpret_cast<const char *>(&value), sizeof(value)); }
void ggufString(std::string &s, const std::string &value) { append<std::uint64_t>(s, value.size()); s += value; }
std::string fixture() {
    // A real GGUF v3 metadata layout with zero tensors. Deliberately no model weights.
    std::string data = "GGUF";
    append<std::uint32_t>(data, 3); append<std::uint64_t>(data, 0); append<std::uint64_t>(data, 3);
    for (const auto &[key, value] : std::vector<std::pair<std::string, std::string>>{
            {"general.architecture", "llama"}, {"general.name", "ShaderixFrame shared fixture"},
            {"tokenizer.ggml.model", "gpt2"}}) {
        ggufString(data, key); append<std::uint32_t>(data, 8); ggufString(data, value);
    }
    while (data.size() % 32) data += '\0';
    return data;
}
cymodelhub::Model prepare(cymodelhub::Client &client, const fs::path &root) {
    auto folder = root / fs::path(u8"modèles partagés");
    auto file = folder / "shaderix-fixture.gguf";
    fs::create_directories(folder);
    const auto data = fixture();
    if (!fs::exists(file)) std::ofstream(file, std::ios::binary).write(data.data(), data.size());
    check(cymcp::sha256_file(file) == cymcp::sha256(data), "Fixture content changed");
    cymodelhub::Package package;
    package.name = "ShaderixFrame shared fixture"; package.repository = "shaderixframe-test/shared-fixture";
    package.revision = "0123456789abcdef0123456789abcdef01234567";
    package.format = "gguf"; package.type = "model"; package.modality = "text"; package.architecture = "llama";
    package.entry = file.filename().string(); package.application = "ShaderixFrame test";
    package.files = {{package.entry, data.size(), cymcp::sha256(data), "weights"}};
    return client.wait(client.register_model(folder, package), std::chrono::seconds(15));
}
int main(int argc, char **argv) {
    if (argc < 5) return 2;
    const std::string mode = argv[1];
    cymodelhub::Options options;
    options.service_executable = fs::u8path(argv[2]); options.data_directory = fs::u8path(argv[3]);
    options.start_timeout = std::chrono::seconds(5); options.request_timeout = std::chrono::seconds(3);
    if (mode == "alive" || mode == "stop") options.start_service = false;
    const auto root = fs::u8path(argv[4]);
    try {
        cymodelhub::Client client(options);
        if (mode == "stop") { client.invoke("hub_shutdown"); return 0; }
        if (mode == "alive") { check(client.available(), "Private service unavailable"); std::cout << "alive\n"; return 0; }
        auto model = prepare(client, root);
        const auto entry = model.path / "shaderix-fixture.gguf";
        if (mode == "prepare") {
            std::cout << J{{"id", model.id}, {"entry", cymcp::path_utf8(entry)}, {"path", cymcp::path_utf8(model.path)}}.dump() << '\n';
            return 0;
        }
        check(argc >= 7, "Missing engine fixture arguments");
        const auto digest = cymcp::sha256_file(entry);
        sf::ModelHubSettings settings;
        settings.serviceExecutable = options.service_executable; settings.engineExecutable = fs::u8path(argv[5]);
        settings.engineArguments = {argv[6], "--fixture-audit", cymcp::path_utf8(root / "engine-audit.json")};
        const auto config = root / "assistant-config.json";
        { std::ofstream(config) << J{{"access_profile", "protected"}, {"custom", 42}, {"modelhub", {{"future_setting", true}}}}.dump(); }
        settings.save(config);
        { std::ifstream input(config); J data; input >> data;
          check(data["access_profile"] == "protected" && data["custom"] == 42 && data["modelhub"]["future_setting"] == true,
                "Settings replaced existing user choices"); }
        check(sf::ModelHubSettings::load(config).engineArguments == settings.engineArguments, "Settings did not round trip");
        {
            sf::ModelHub hub(options);
            const auto start = std::chrono::steady_clock::now();
            check(hub.refresh(), "Refresh rejected");
            check(std::chrono::steady_clock::now() - start < std::chrono::milliseconds(100), "Catalogue blocked caller");
            idle(hub);
            check(hub.state().error.empty() && hub.state().total == 1, "Shared catalogue failed");
            hub.resolve("ShaderixFrame shared fixture"); idle(hub);
            check(hub.state().resolved && hub.state().resolved->id == model.id, "Synthetic model was not resolved");
            hub.resolve("shaderixframe-model-absent-9c73ea"); idle(hub);
            check(!hub.state().resolved && hub.state().errorCode == "ModelAbsent", "Missing model did not remain absent");
            hub.load("nonexistent-id-9c73ea", settings, root / "engine-private"); idle(hub);
            check(hub.state().checked && hub.state().checked->status == cymodelhub::Availability::absent &&
                  !hub.state().engineReady, "Absent model started an engine");
            check(!fs::exists(root / "engine-audit.json"), "Engine ran before strict ready result");
            const auto engineStart = std::chrono::steady_clock::now();
            hub.load(model.id, settings, root / "engine-private");
            check(std::chrono::steady_clock::now() - engineStart < std::chrono::milliseconds(100), "Engine startup blocked caller");
            check(!hub.refresh(), "Concurrent operation was not serialized"); idle(hub);
            if (!hub.state().error.empty()) throw std::runtime_error(hub.state().errorCode + ": " + hub.state().error);
            check(hub.state().checked->ready() && hub.state().engineReady && fs::equivalent(hub.state().loadedPath, entry),
                  "Ready entry was not passed directly to the engine");
            std::ifstream auditInput(root / "engine-audit.json"); J audit; auditInput >> audit; auditInput.close();
            check(fs::equivalent(fs::u8path(audit.at("model").get<std::string>()), entry) && audit.at("sha256") == digest,
                  "Engine opened another copy or other bytes");
            auto registry = std::make_shared<cymcp::ProviderRegistry>();
            cymcp::ChatController chat(registry);
            cymcp::ChatConnection connection;
            connection.provider_id = "llama.cpp"; connection.automatic_model = true;
            connection.provider.settings["base_url"] = hub.engineUrl(); connection.provider.api_key = hub.engineToken();
            chat.open(connection); until([&] { chat.poll(); return !chat.state().busy; });
            check(chat.state().connected && chat.state().model == "fixture-shared-model", "Shared engine did not connect through existing provider");
            chat.send("Use the shared model fixture"); until([&] {
                chat.poll();
                return !chat.state().busy && (!chat.state().error_code.empty() ||
                    (!chat.state().messages.empty() && chat.state().messages.back().role == "assistant"));
            });
            if (!chat.state().error_code.empty()) {
                std::ifstream diagnostic(root / "engine-audit.json"); J details; diagnostic >> details;
                throw std::runtime_error(chat.state().error_code + ": " + chat.state().error_message +
                                         " " + details.value("fixture_error", std::string()));
            }
            check(!chat.state().messages.empty() && chat.state().messages.back().markdown == "Shared fixture response.",
                  "Existing ChatController could not use the shared model");
            check(cymcp::sha256_file(entry) == digest, "Shared model was modified");
            for (auto &file : fs::recursive_directory_iterator(root / "engine-private"))
                check(file.path().extension() != ".gguf", "Model copied to the application's private workspace");
        }
        auto passive = options; passive.start_service = false;
        check(cymodelhub::Client(passive).available(), "Closing the application adapter stopped CyModelHub");
        auto unavailable = options; unavailable.start_service = false; unavailable.data_directory = root / "unavailable-profile";
        { sf::ModelHub missing(unavailable); missing.refresh(); idle(missing);
          check(missing.state().errorCode == "ServiceUnavailable", "Unavailable service error was lost"); }
        check(cymcp::sha256_file(entry) == digest, "Shared model removed or changed during shutdown");
        std::cout << J{{"passed", true}, {"shared_entry", cymcp::path_utf8(entry)}, {"service_survived", true}}.dump() << '\n';
        return 0;
    } catch (const std::exception &e) { std::cerr << cymcp::redact_error_message(e.what()) << '\n'; return 1; }
}
