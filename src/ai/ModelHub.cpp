// SPDX-License-Identifier: AGPL-3.0-only
#include "ai/ModelHub.h"
#include <cymcp/local.hpp>
#include <windows.h>
#include <fstream>
#include <future>

namespace sf {
namespace {
using J = cymcp::Json;
std::filesystem::path path(const std::string &s) { return std::filesystem::u8path(s); }
J configuration(const std::filesystem::path &file) {
    if (file.empty() || !std::filesystem::exists(file)) return J::object();
    if (std::filesystem::file_size(file) > 1024 * 1024)
        throw cymcp::Error("InvalidOptions", "Assistant configuration is too large");
    std::ifstream input(file, std::ios::binary);
    if (!input) throw cymcp::Error("FileError", "Cannot read assistant configuration");
    auto data = cymcp::parse_json(std::string(std::istreambuf_iterator<char>(input), {}));
    if (!data.is_object()) throw cymcp::Error("InvalidOptions", "Assistant configuration must be an object");
    return data;
}
}
ModelHubSettings ModelHubSettings::load(const std::filesystem::path &file) {
    ModelHubSettings result;
    auto data = configuration(file).value("modelhub", J::object());
    if (!data.is_object()) throw cymcp::Error("InvalidOptions", "modelhub settings must be an object");
    result.serviceExecutable = path(data.value("service_executable", std::string()));
    result.engineExecutable = path(data.value("engine_executable", std::string()));
    result.engineArguments = data.value("engine_arguments", std::vector<std::string>{});
    return result;
}
void ModelHubSettings::save(const std::filesystem::path &file) const {
    if (file.empty()) throw cymcp::Error("InvalidOptions", "Assistant configuration path is missing");
    auto data = configuration(file);
    auto &hub = data["modelhub"];
    if (hub.is_null()) hub = J::object();
    if (!hub.is_object()) throw cymcp::Error("InvalidOptions", "modelhub settings must be an object");
    hub["service_executable"] = cymcp::path_utf8(serviceExecutable);
    hub["engine_executable"] = cymcp::path_utf8(engineExecutable);
    hub["engine_arguments"] = engineArguments;
    if (!std::filesystem::exists(file.parent_path())) cymcp::private_directory(file.parent_path());
    auto temporary = file;
    temporary += L"." + path(cymcp::random_token(16)).wstring() + L".pending";
    try {
        auto text = data.dump(2) + "\n";
        auto output = cymcp::open_private_output_file(temporary);
        if (fwrite(text.data(), 1, text.size(), output.get()) != text.size() || fflush(output.get()))
            throw cymcp::Error("FileError", "Cannot save model settings");
        output.reset();
        if (!MoveFileExW(temporary.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw cymcp::Error("FileError", "Cannot publish model settings");
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}

struct ModelHub::Impl {
    struct Worker {
        std::unique_ptr<cymcp::LocalEngine> engine;
        cymcp::Cancellation cancellation;
    };
    struct Result {
        State state;
        std::string url, token;
    };
    cymodelhub::Options options;
    std::shared_ptr<Worker> worker = std::make_shared<Worker>();
    std::future<Result> pending;
    State state;
    std::string url, token;
    explicit Impl(cymodelhub::Options opts) : options(std::move(opts)) {}
    template<class F> bool start(F operation) {
        if (state.busy) return false;
        state.busy = true;
        state.error.clear(); state.errorCode.clear();
        auto previous = Result{state, url, token};
        auto work = worker;
        auto opts = options;
        pending = std::async(std::launch::async, [operation=std::move(operation), previous=std::move(previous), work, opts]() mutable {
            previous.state.busy = false;
            try {
                cymodelhub::Client client(opts);
                operation(client, *work, previous);
            } catch (const cymodelhub::Error &e) {
                previous.state.errorCode = e.code;
                previous.state.error = cymcp::redact_error_message(e.what());
            } catch (const cymcp::Error &e) {
                previous.state.errorCode = e.code;
                previous.state.error = cymcp::redact_error_message(e.what());
            } catch (const std::exception &e) {
                previous.state.errorCode = "ModelHubError";
                previous.state.error = cymcp::redact_error_message(e.what());
            }
            return previous;
        });
        return true;
    }
    ~Impl() {
        worker->cancellation.cancel();
        if (pending.valid()) pending.wait();
        // Shutdown of our child stays off the rendering thread as well.
        auto cleanup = std::async(std::launch::async, [work=worker] { work->engine.reset(); });
        cleanup.wait();
    }
};
ModelHub::ModelHub(cymodelhub::Options options) : impl(std::make_unique<Impl>(std::move(options))) {}
ModelHub::~ModelHub() = default;
void ModelHub::configure(const ModelHubSettings &settings) {
    if (impl->state.busy) throw cymcp::Error("Busy", "Wait for the current model operation");
    impl->options.service_executable = settings.serviceExecutable;
}
bool ModelHub::refresh(const cymodelhub::Query &query) {
    return impl->start([query](auto &client, auto &, auto &out) {
        out.state.models = client.list(query, &out.state.total);
    });
}
bool ModelHub::resolve(const std::string &wanted) {
    return impl->start([wanted](auto &client, auto &, auto &out) {
        out.state.resolved = client.resolve(wanted);
        if (!out.state.resolved) throw cymodelhub::Error("ModelAbsent", "The requested model is absent from CyModelHub");
    });
}
bool ModelHub::load(const std::string &id, const ModelHubSettings &settings, const std::filesystem::path &privateWork) {
    return impl->start([id, settings, privateWork](auto &client, auto &work, auto &out) {
        cymodelhub::Requirement need;
        need.id = id; need.format = "gguf"; need.type = "model"; need.modality = "text";
        // A user chooses an arbitrary installed model, without a publisher hash contract.
        // Ask the service for exact identity/layout compatibility, not invented integrity evidence.
        need.integrity = "none";
        out.state.checked = client.check(need);
        const auto &found = *out.state.checked;
        if (!found.ready()) {
            std::string detail = "CyModelHub: " + found.status_name;
            for (const auto &reason : found.reasons) detail += "; " + reason;
            throw cymodelhub::Error("ModelNotReady", detail);
        }
        if (found.model && found.model->unsafe)
            throw cymodelhub::Error("UnsupportedModel", "Unsafe model formats cannot be loaded");
        if (settings.engineExecutable.empty())
            throw cymcp::Error("EngineMissing", "Choose an installed llama-server executable in the CyModelHub connection settings");
        cymcp::LocalEngineOptions options;
        options.process.executable = settings.engineExecutable;
        options.process.arguments = settings.engineArguments;
        options.model = found.entry.empty() ? found.path : found.entry;
        options.private_work_directory = privateWork;
        options.startup_timeout = std::chrono::seconds(120);
        auto next = std::make_unique<cymcp::LocalEngine>(options);
        cymcp::CallContext context;
        context.cancellation = work.cancellation;
        next->start(context);
        out.url = next->base_url(); out.token = next->token();
        out.state.loadedPath = options.model;
        out.state.engineReady = true;
        work.engine = std::move(next);
    });
}
bool ModelHub::stopEngine() {
    return impl->start([](auto &, auto &work, auto &out) {
        work.engine.reset(); out.state.engineReady = false; out.state.loadedPath.clear();
        out.url.clear(); out.token.clear();
    });
}
void ModelHub::poll() {
    if (impl->pending.valid() && impl->pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto result = impl->pending.get();
        impl->state = std::move(result.state);
        impl->url = std::move(result.url); impl->token = std::move(result.token);
    }
}
const ModelHub::State &ModelHub::state() const { return impl->state; }
std::string ModelHub::engineUrl() const { return impl->url; }
std::string ModelHub::engineToken() const { return impl->token; }
} // namespace sf
