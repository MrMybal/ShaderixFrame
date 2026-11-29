// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cymodelhub/client.hpp>
#include <cymcp/core.hpp>
#include <memory>

namespace sf {
struct ModelHubSettings {
    std::filesystem::path serviceExecutable, engineExecutable;
    std::vector<std::string> engineArguments;
    static ModelHubSettings load(const std::filesystem::path &configuration);
    void save(const std::filesystem::path &configuration) const;
};

// Calls and engine startup run on one worker. State and poll() belong to the UI thread.
// Destruction stops only the engine we started; the shared Hub service keeps running.
class ModelHub {
    struct Impl;
    std::unique_ptr<Impl> impl;
  public:
    static constexpr const char *setupUrl = "https://github.com/MrMybal/CyModelHub/releases/latest";
    struct State {
        bool busy = false, engineReady = false;
        std::vector<cymodelhub::Model> models;
        std::size_t total = 0;
        std::optional<cymodelhub::Model> resolved;
        std::optional<cymodelhub::Resolution> checked;
        std::filesystem::path loadedPath;
        std::string errorCode, error;
    };
    explicit ModelHub(cymodelhub::Options = {});
    ~ModelHub();
    ModelHub(const ModelHub &) = delete;
    ModelHub &operator=(const ModelHub &) = delete;
    void configure(const ModelHubSettings &);
    bool refresh(const cymodelhub::Query & = {});
    bool resolve(const std::string &wanted);
    bool load(const std::string &id, const ModelHubSettings &, const std::filesystem::path &privateWork);
    bool stopEngine();
    void poll();
    const State &state() const;
    // Used only to connect the existing ChatController, never exposed in diagnostics/settings.
    std::string engineUrl() const;
    std::string engineToken() const;
};
} // namespace sf
