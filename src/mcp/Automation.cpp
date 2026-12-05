#include "mcp/Automation.h"
#include <cymcp/insight.hpp>
#ifdef CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

namespace sf {
using J = cymcp::Json;
cymcp::LocalAccessProfile AutomationOptions::parseProfile(const std::string &name) {
    if (name == "free") return cymcp::LocalAccessProfile::free;
    if (name == "local_controlled") return cymcp::LocalAccessProfile::local_controlled;
    if (name == "token_only") return cymcp::LocalAccessProfile::token_only;
    if (name == "protected" || name == "protected_access") return cymcp::LocalAccessProfile::protected_access;
    throw cymcp::Error("InvalidArguments", "Unknown MCP access profile");
}
const char *AutomationOptions::profileName(cymcp::LocalAccessProfile profile) {
    switch (profile) {
    case cymcp::LocalAccessProfile::free: return "free";
    case cymcp::LocalAccessProfile::local_controlled: return "local_controlled";
    case cymcp::LocalAccessProfile::token_only: return "token_only";
    default: return "protected";
    }
}
void AutomationOptions::saveProfile(cymcp::LocalAccessProfile profile) const {
    auto path = configurationFile.empty() ? privateDirectory / "automation.json" : configurationFile;
    J data = J::object();
    if (std::filesystem::exists(path)) {
        std::ifstream input(path, std::ios::binary);
        if (!input) throw cymcp::Error("FileError", "Cannot read automation configuration");
        data = cymcp::parse_json(std::string(std::istreambuf_iterator<char>(input), {}));
        if (!data.is_object()) throw cymcp::Error("InvalidOptions", "Configuration must be an object");
    }
    data["access_profile"] = profileName(profile);
    if (!std::filesystem::exists(path.parent_path())) cymcp::private_directory(path.parent_path());
    auto temporary = path;
    temporary += L"." + sx::Widen(cymcp::random_token(16)) + L".pending";
    try {
        auto text = data.dump(2) + "\n";
        auto stream = cymcp::open_private_output_file(temporary);
        if (fwrite(text.data(), 1, text.size(), stream.get()) != text.size() || fflush(stream.get()))
            throw cymcp::Error("FileError", "Cannot save MCP access profile");
        stream.reset();
        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw cymcp::Error("FileError", "Cannot publish MCP access profile");
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}
AutomationOptions AutomationOptions::load(const std::filesystem::path &file, const std::filesystem::path &defaultDirectory) {
    AutomationOptions result;
    wchar_t local[32768]{};
    if (!defaultDirectory.empty())
        result.privateDirectory = defaultDirectory;
#ifndef _WIN32
    else if (const char *config = std::getenv("XDG_CONFIG_HOME"); config && *config)
        result.privateDirectory = sx::Utf8Path(config) / "ShaderixFrame/Assistant";
    else if (const char *home = std::getenv("HOME"); home && *home)
        result.privateDirectory = sx::Utf8Path(home) / ".config/ShaderixFrame/Assistant";
#endif
    else if (GetEnvironmentVariableW(L"LOCALAPPDATA", local, 32768))
        result.privateDirectory = std::filesystem::path(local) / L"ShaderixFrame" / L"Assistant";
    else
        result.privateDirectory = std::filesystem::temp_directory_path() / L"ShaderixFrame-Assistant";
    result.configurationFile = std::filesystem::absolute(file.empty() ? result.privateDirectory / "automation.json" : file);
    if (file.empty() && !std::filesystem::exists(result.configurationFile))
        return result;
    std::ifstream stream(result.configurationFile, std::ios::binary);
    if (!stream)
        throw cymcp::Error("FileError", "Cannot read automation configuration");
    std::string text((std::istreambuf_iterator<char>(stream)), {});
    auto data = cymcp::parse_json(text);
    if (!data.is_object()) throw cymcp::Error("InvalidOptions", "Configuration must be an object");
    if (data.contains("access_profile")) {
        result.accessProfile = parseProfile(data.at("access_profile").get<std::string>());
        result.explicitProfile = true;
    }
    result.compact = data.value("compact", result.compact);
    result.spool = data.value("disk_spooling", result.spool);
    result.notifications = data.value("notifications", result.notifications);
    result.metrics = data.value("performance", result.metrics);
    result.codeMode = data.value("code_mode", result.codeMode);
    const auto documentation = data.value("documentation", J::object());
    result.documentation = documentation.value("enabled", result.documentation);
    result.documentationEntries = documentation.value("entries", J::array());
    if (!result.documentationEntries.is_array())
        throw cymcp::Error("InvalidOptions", "Documentation entries must be an array");
    if (documentation.contains("directory"))
        result.documentationDirectory = result.configurationFile.parent_path() /
            sx::Utf8Path(documentation.at("directory").get<std::string>());
    else if (!result.documentationEntries.empty())
        result.documentationDirectory = result.configurationFile.parent_path();
    result.inlineBytes = data.value("inline_bytes", result.inlineBytes);
    result.chunkBytes = data.value("chunk_bytes", result.chunkBytes);
    result.memoryBytes = data.value("memory_bytes", result.memoryBytes);
    result.diskBytes = data.value("disk_bytes", result.diskBytes);
    result.retentionSeconds = data.value("retention_seconds", result.retentionSeconds);
    result.cacheSeconds = data.value("cache_seconds", result.cacheSeconds);
    if (data.contains("private_directory"))
        result.privateDirectory = sx::Utf8Path(data.at("private_directory").get<std::string>());
    result.remoteServers = data.value("remote_servers", J::array());
    if (result.retentionSeconds < 1 || result.cacheSeconds < 0 || result.chunkBytes < 1024 ||
        result.chunkBytes > 1024 * 1024 || result.memoryBytes < result.chunkBytes ||
        result.inlineBytes < 1024 || result.inlineBytes > 1024 * 1024 ||
        result.diskBytes < result.chunkBytes || !result.remoteServers.is_array())
        throw cymcp::Error("InvalidOptions", "Invalid automation quotas or retention");
    return result;
}
namespace {
bool readOnly(const std::string &name) {
    return name.starts_with("get_") || name.starts_with("list_") || name.starts_with("inspect_") ||
           name.starts_with("validate_") || name == "status" || name == "export_status" ||
           name == "mask_tracking_status" || name == "media_status";
}
J native(const Json &data) {
    return cymcp::parse_json(data.Dump(0), cymcp::provider_message_limit);
}
Json legacy(const J &data) {
    Json result;
    if (!Json::Parse(data.dump(), result))
        throw cymcp::Error("InvalidJson", "Cannot convert application arguments");
    return result;
}
// Use the actual inherited Windows handles even when the executable has a GUI subsystem.
struct LegacyInitialization {
    std::mutex mutex;
    std::map<std::string, std::string> versions;
};
class InputBuffer : public std::streambuf {
    LegacyInitialization &legacy;
    std::string pending, ready;
    int_type underflow() override {
        size_t newline;
        while ((newline = pending.find('\n')) == std::string::npos) {
            char data[4096];
            DWORD count = 0;
            if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), data, sizeof(data), &count, nullptr) || !count)
                return traits_type::eof();
            pending.append(data, count);
            if (pending.size() > cymcp::provider_message_limit)
                throw cymcp::Error("MessageTooLarge", "MCP request exceeds the memory guard");
        }
        ready = pending.substr(0, newline + 1);
        pending.erase(0, newline + 1);
        auto request = J::parse(ready, nullptr, false);
        if (request.is_object() && request.value("method", J()) == "initialize" && request.contains("id") &&
            request.value("params", J::object()).is_object()) {
            auto version = request["params"].value("protocolVersion", std::string{});
            if (version == "2025-03-26" || version == "2024-11-05") {
                {
                    std::lock_guard lock(legacy.mutex);
                    legacy.versions[request["id"].dump()] = version;
                }
                request["params"]["protocolVersion"] = "2025-06-18";
                ready = request.dump() + "\n";
            }
        }
        setg(ready.data(), ready.data(), ready.data() + ready.size());
        return traits_type::to_int_type(*gptr());
    }

  public:
    explicit InputBuffer(LegacyInitialization &state) : legacy(state) {}
};
class OutputBuffer : public std::streambuf {
    LegacyInitialization &legacy;
    std::string pending;
    std::streamsize write(const char *data, std::streamsize size) {
        std::streamsize total = 0;
        while (total < size) {
            DWORD count = 0;
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), data + total,
                           DWORD(std::min<std::streamsize>(size - total, 1024 * 1024)), &count, nullptr) ||
                !count)
                break;
            total += count;
        }
        return total;
    }
    std::streamsize xsputn(const char *data, std::streamsize size) override {
        std::lock_guard lock(legacy.mutex);
        if (legacy.versions.empty() && pending.empty())
            return write(data, size);
        pending.append(data, size);
        size_t newline;
        while ((newline = pending.find('\n')) != std::string::npos) {
            auto line = pending.substr(0, newline);
            pending.erase(0, newline + 1);
            auto response = J::parse(line, nullptr, false);
            if (response.is_object() && response.contains("id")) {
                auto found = legacy.versions.find(response["id"].dump());
                if (found != legacy.versions.end()) {
                    if (response.contains("result") && response["result"].contains("protocolVersion")) {
                        response["result"]["protocolVersion"] = found->second;
                        line = response.dump();
                    }
                    legacy.versions.erase(found);
                }
            }
            line += '\n';
            if (write(line.data(), line.size()) != line.size())
                return 0;
        }
        return size;
    }
    int_type overflow(int_type c) override {
        if (traits_type::eq_int_type(c, traits_type::eof()))
            return traits_type::not_eof(c);
        char value = traits_type::to_char_type(c);
        return xsputn(&value, 1) == 1 ? c : traits_type::eof();
    }

  public:
    explicit OutputBuffer(LegacyInitialization &state) : legacy(state) {}
};
} // namespace
std::string Automation::gatewayName(const std::string &name) {
    if (name.find('.') != std::string::npos) return name;
    static const std::set<std::string> audio = {"normalize_loudness", "enhance_voice", "auto_duck",
        "remove_silences", "show_plugin_editor", "capture_plugin_state", "get_plugin_state",
        "set_plugin_state", "save_plugin_preset", "load_plugin_preset"};
    static const std::set<std::string> graphics = {"video_scopes", "set_color_management",
        "set_source_color", "add_generator", "add_adjustment_layer", "inspect_ofx", "key_background"};
    static const std::set<std::string> animation = {"apply_animation", "add_title", "set_title",
        "apply_title_style", "add_lower_third", "set_subtitle_style"};
    std::string category = "timeline";
    if (name.starts_with("ui_") || name.find("_ui_") != std::string::npos) category = "ui";
    else if (name == "status" || name.find("project") != std::string::npos || name == "set_sequence" ||
             name.find("version") != std::string::npos) category = "project";
    else if (name == "undo" || name == "redo" || name == "get_history") category = "history";
    else if (name.find("export") != std::string::npos || name == "render_frame") category = "delivery";
    else if (audio.contains(name)) category = "audio";
    else if (graphics.contains(name)) category = "graphics";
    else if (animation.contains(name)) category = "animation";
    else if (name.find("media") != std::string::npos || name.find("import") != std::string::npos ||
             name.find("source") != std::string::npos || name == "prepare_proxy" ||
             name == "set_preview_proxies") category = "media";
    else if (name.find("mix") != std::string::npos || name.find("audio") != std::string::npos ||
             name.find("bus") != std::string::npos || name.find("send") != std::string::npos ||
             name.find("beat") != std::string::npos || name.find("dsp") != std::string::npos)
        category = "audio";
    else if (name.find("graph") != std::string::npos || name.find("shader") != std::string::npos ||
             name.find("effect") != std::string::npos || name.find("lut") != std::string::npos ||
             name.find("mask") != std::string::npos || name.find("grade") != std::string::npos)
        category = "graphics";
    else if (name.find("motion") != std::string::npos || name.find("keyframe") != std::string::npos ||
             name.find("parameter") != std::string::npos) category = "animation";
    return category + "." + name;
}
struct Automation::Impl {
    Session &session;
    Protocol protocol;
    AutomationOptions options;
    std::thread::id owner = std::this_thread::get_id();
    std::atomic<bool> writes = false, stopping = false;
    bool discardOnce = false, discardAlways = false;
    std::shared_ptr<cymcp::Registry> operations;
    std::shared_ptr<cymcp::Registry> categorized;
    std::shared_ptr<cymcp::ResourceRegistry> resources;
    std::shared_ptr<cymcp::ChangeFeed> changes;
    std::shared_ptr<cymcp::PerformanceMonitor> monitor;
    std::unique_ptr<cymcp::ToolGateway> gateway;
#ifdef CYMCP_HAS_CODE_MODE
    std::unique_ptr<cymcp::CodeModeGateway> codeGateway;
#endif
    std::shared_ptr<const cymcp::Registry> exposed;
    std::unique_ptr<cymcp::McpServer> server, compactServer;
    std::unique_ptr<cymcp::LocalHttpServer> http;
    std::filesystem::path descriptor;
    std::string descriptorFingerprint, httpUrl;
    std::mutex mutex, remoteMutex;
    std::deque<std::function<void()>> pending;
    std::future<void> remoteFuture;
    cymcp::Cancellation remoteCancellation;
    std::string remoteMessage = "Not connected";
    std::string snapshot;
    std::map<std::string, std::function<J(const J &, const cymcp::CallContext &)>> hostHandlers;
    cymcp::Clock::time_point nextSnapshot{};
    Impl(Session &s, AutomationOptions o) : session(s), protocol(s), options(std::move(o)) {
#ifndef CYMCP_HAS_CODE_MODE
        if (options.codeMode)
            throw cymcp::Error("Unsupported", "Rebuild with CYMCP_BUILD_CODE_MODE=ON to enable code_mode");
#endif
        const auto access = cymcp::local_access_settings(options.accessProfile);
        operations = std::make_shared<cymcp::Registry>(
            access.control_operations ? cymcp::Policy([this](const auto &, const std::string &name, const auto &) {
                return !stopping &&
                               (operations->describe(name).at("annotations").value("readOnlyHint", false) ||
                                writes)
                           ? cymcp::Decision::allow
                           : cymcp::Decision::deny;
            }) : cymcp::Policy::allow_all());
        categorized = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
        if (options.notifications) {
            changes = std::make_shared<cymcp::ChangeFeed>();
            operations->set_change_feed(changes);
            categorized->set_change_feed(changes);
        }
        if (options.metrics) {
            cymcp::PerformanceOptions p;
            p.jsonl_file =
                options.privateDirectory / ("performance-" + std::to_string(GetCurrentProcessId()) + "-" +
                                            cymcp::random_token(16) + ".jsonl");
            monitor = std::make_shared<cymcp::PerformanceMonitor>(p);
            operations->set_performance_monitor(monitor);
        }
        cymcp::ResourceOptions ro;
        ro.chunk_bytes = options.chunkBytes;
        ro.max_stored_bytes = options.memoryBytes;
        ro.result_ttl = std::chrono::seconds(options.retentionSeconds);
        ro.max_disk_bytes = options.diskBytes;
        if (options.spool)
            ro.disk_directory = options.privateDirectory / "results";
        resources = std::make_shared<cymcp::ResourceRegistry>(cymcp::Policy::allow_all(), ro);
        resources->set_change_feed(changes);
        for (const auto &tool : native(protocol.tools())) {
            cymcp::Operation op;
            op.name = tool.at("name");
            op.description = tool.at("description");
            op.input_schema = tool.at("inputSchema");
            op.output_schema = {
                {"type", "object"}, {"properties", {{"ok", {{"type", "boolean"}}}}}, {"required", {"ok"}}};
            if (op.name == "status") {
                for (auto key : {"project"})
                    op.output_schema["properties"][key] = {{"type", "object"}};
                for (auto key : {"playing", "dirty"})
                    op.output_schema["properties"][key] = {{"type", "boolean"}};
                op.output_schema["properties"]["time"] = {{"type", "number"}};
                op.output_schema["properties"]["version"] = {{"type", "string"}};
                op.output_schema["properties"]["exports"] = {{"type", "array"},
                                                             {"items", {{"type", "object"}}}};
                op.output_schema["properties"]["selected"] = {{"type", "integer"}};
                op.output_schema["properties"]["selection"] = {{"type", "array"},
                                                               {"items", {{"type", "integer"}}}};
                op.output_schema["required"] = {"ok",      "project", "time",     "playing",  "dirty",
                                                "version", "exports", "selected", "selection"};
            } else if (op.name == "get_history") {
                for (auto key : {"past", "future"})
                    op.output_schema["properties"][key] = {{"type", "array"},
                                                           {"items", {{"type", "string"}}}};
                op.output_schema["required"] = {"ok", "past", "future"};
            }
            op.read_only = readOnly(op.name);
            auto name = op.name;
            op.handler = [this, name](const J &args, const cymcp::CallContext &context) {
                return dispatch(name, args, context);
            };
            publish(std::move(op));
        }
        cymcp::ToolGatewayOptions go;
        go.inline_bytes = options.inlineBytes;
        go.resources = ro;
        if (options.documentation) go.documentation = documentationLinks();
#ifdef CYMCP_HAS_CODE_MODE
        if (options.codeMode) {
            cymcp::CodeModeOptions co;
            co.gateway = go;
            codeGateway = std::make_unique<cymcp::CodeModeGateway>(categorized, co, resources);
            exposed = codeGateway->tools();
        } else
#endif
        {
            gateway = std::make_unique<cymcp::ToolGateway>(categorized, go, resources);
            exposed = gateway->tools();
        }
        cymcp::McpServerOptions mo;
        mo.page_size = 1000;
        mo.cache_ttl = std::chrono::seconds(options.cacheSeconds);
        mo.resources = resources;
        mo.changes = changes;
        mo.performance = monitor;
        server = std::make_unique<cymcp::McpServer>(*operations, "ShaderixFrame", mo);
        compactServer = std::make_unique<cymcp::McpServer>(*exposed, "ShaderixFrame", mo);
        refresh();
    }
    cymcp::McpServer &publicServer() {
        return *(options.compact || options.codeMode || options.documentation ? compactServer : server);
    }
    // Forward aliases through the original Registry: policy, schemas and context remain authoritative.
    void publish(cymcp::Operation op, bool replace = false) {
        auto alias = op;
        const auto name = op.name;
        alias.name = Automation::gatewayName(name);
        alias.handler = [target = operations, name](const J &args, const cymcp::CallContext &context) {
            return target->invoke(name, args, context);
        };
        if (replace) {
            operations->replace(std::move(op));
            categorized->replace(std::move(alias));
        } else {
            operations->add(std::move(op));
            categorized->add(std::move(alias));
        }
    }
    std::vector<cymcp::DocumentationLink> documentationLinks() {
        std::vector<cymcp::DocumentationLink> links;
        auto entries = options.documentationEntries;
        if (entries.empty()) {
            auto application = options.applicationDirectory;
            if (application.empty()) {
                wchar_t executable[32768]{};
                if (!GetModuleFileNameW(nullptr, executable, 32768))
                    throw cymcp::Error("FileError", "Cannot locate application documentation");
                application = sx::Utf8Path(sx::Narrow(executable)).parent_path();
            }
            const auto directory = options.documentationDirectory.empty()
                ? application / "Documentation" : options.documentationDirectory;
            auto fileUri = [](const std::filesystem::path &file) {
                auto path = cymcp::path_utf8(std::filesystem::absolute(file));
                std::replace(path.begin(), path.end(), '\\', '/');
                std::string uri = path.starts_with('/') ? "file://" : "file:///";
                constexpr char hex[] = "0123456789ABCDEF";
                for (size_t i = 0; i < path.size(); ++i) {
                    const auto c = static_cast<unsigned char>(path[i]);
                    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                        (c >= '0' && c <= '9') || c == '/' || c == '-' || c == '_' ||
                        c == '.' || c == '~' || (c == ':' && i == 1)) uri += char(c);
                    else { uri += '%'; uri += hex[c >> 4]; uri += hex[c & 15]; }
                }
                return uri;
            };
            auto addText = [&](const char *id, const char *title, const char *kind,
                               const std::filesystem::path &file, const char *language) {
                J entry = {{"id", id}, {"title", title}, {"kind", kind}, {"format", "markdown"},
                    {"mime_type", "text/markdown"}, {"language", language},
                    {"uri", std::string("shaderixframe://documentation/") + id}};
                if (std::filesystem::is_regular_file(file))
                    entry["local_file"] = cymcp::path_utf8(std::filesystem::absolute(file));
                entries.push_back(std::move(entry));
            };
            addText("ai-guide", "ShaderixFrame agent guide", "ai", directory / "DocAI.md", "en");
            addText("mcp-reference", "ShaderixFrame MCP reference", "app", application / "docs/MCP.md", "fr");
            for (const auto *language : {"en", "fr"})
                entries.push_back({{"id", std::string("manual-") + language},
                    {"title", std::string("ShaderixFrame complete manual (") + language + ")"},
                    {"uri", fileUri(directory / "Documentation.html") + "#/" + language + "/welcome"},
                    {"kind", "app"}, {"format", "cydoc"}, {"mime_type", "text/html"}, {"language", language}});
        }
        for (const auto &entry : entries) {
            cymcp::DocumentationLink link;
            link.id = entry.at("id"); link.title = entry.at("title"); link.uri = entry.at("uri");
            link.kind = entry.value("kind", "app"); link.format = entry.value("format", "link");
            link.mime_type = entry.value("mime_type", "");
            link.description = entry.value("description", "");
            link.language = entry.value("language", ""); link.version = entry.value("version", "");
            if (entry.contains("local_file")) {
                auto path = sx::Utf8Path(entry.at("local_file").get<std::string>());
                if (path.is_relative()) path = options.documentationDirectory / path;
                path = std::filesystem::canonical(path);
                const auto size = std::filesystem::file_size(path);
                if (size > 16 * 1024 * 1024)
                    throw cymcp::Error("InvalidOptions", "Readable documentation exceeds 16 MiB");
                struct Snapshot { std::mutex mutex; std::shared_ptr<const std::string> bytes; };
                auto snapshot = std::make_shared<Snapshot>();
                cymcp::Resource r;
                r.uri = link.uri; r.name = link.title; r.description = link.description;
                r.mime_type = link.mime_type.empty() ? "text/plain" : link.mime_type;
                r.binary = entry.value("binary", link.format == "pdf");
                r.size = size;
                r.read = [path, size, snapshot](size_t offset, size_t length, const auto &context) {
                    context.cancellation.check();
                    std::lock_guard lock(snapshot->mutex);
                    if (!snapshot->bytes) {
                        std::ifstream input(path, std::ios::binary);
                        if (!input) throw cymcp::Error("FileError", "Cannot read selected documentation");
                        auto bytes = std::make_shared<std::string>(size, '\0');
                        input.read(bytes->data(), std::streamsize(size));
                        if (size_t(input.gcount()) != size || input.peek() != EOF)
                            throw cymcp::Error("ResourceChanged", "Documentation changed; restart to refresh");
                        context.cancellation.check();
                        snapshot->bytes = std::move(bytes);
                    }
                    return snapshot->bytes->substr(std::min(offset, size_t(size)), length);
                };
                resources->add(std::move(r));
            }
            links.push_back(std::move(link));
        }
        return links;
    }
    J business(const std::string &name, const J &args, const cymcp::CallContext &context) {
        CYMCP_INSIGHT_SCOPE("ShaderixFrame/Automation/Business");
        context.cancellation.check();
        if (stopping ||
            (cymcp::local_access_settings(options.accessProfile).control_operations &&
             !operations->describe(name).at("annotations").value("readOnlyHint", false) && !writes))
            throw cymcp::Error("AccessDenied", "Application changes are disabled");
        if (cymcp::local_access_settings(options.accessProfile).control_operations && session.dirty &&
            (name == "new_project" || name == "open_project" || name == "restore_version")) {
            if (!discardOnce && !discardAlways)
                throw cymcp::Error("ConfirmationRequired",
                                   "Save the current project or explicitly allow replacing unsaved work once "
                                   "in Assistant settings; standalone CLI supports --confirm-discard");
            discardOnce = false;
        }
        J result;
        try {
            auto host = hostHandlers.find(name);
            result = host != hostHandlers.end() ? host->second(args, context)
                                                : native(protocol.execute(name, legacy(args)));
        } catch (const cymcp::Error &) {
            throw;
        } catch (const std::exception &e) {
            throw cymcp::Error("OperationFailed", e.what());
        }
        refresh();
        return result;
    }
    J dispatch(std::string name, J args, cymcp::CallContext context) {
        if (std::this_thread::get_id() == owner)
            return business(name, args, context);
        auto promise = std::make_shared<std::promise<J>>();
        auto future = promise->get_future();
        {
            std::lock_guard lock(mutex);
            if (pending.size() >= 128 || stopping)
                throw cymcp::Error("Busy", "Editor call queue unavailable");
            pending.push_back([this, promise, name = std::move(name), args = std::move(args), context] {
                try {
                    promise->set_value(business(name, args, context));
                } catch (...) {
                    promise->set_exception(std::current_exception());
                }
            });
        }
        while (future.wait_for(std::chrono::milliseconds(25)) != std::future_status::ready) {
            context.cancellation.check();
            if (stopping)
                throw cymcp::Error("Cancelled", "Editor is closing");
        }
        return future.get();
    }
    void refresh() {
        auto text = session.project.json().Dump(2);
        if (text == snapshot)
            return;
        snapshot = std::move(text);
        auto bytes = std::make_shared<const std::string>(snapshot);
        cymcp::Resource r;
        r.uri = "shaderixframe://project";
        r.name = "Current sequence";
        r.description = "Immutable current project JSON; follow resource chunks for complete content";
        r.mime_type = "application/json";
        r.size = bytes->size();
        r.read = [bytes](size_t offset, size_t length, const auto &context) {
            context.cancellation.check();
            return bytes->substr(std::min(offset, bytes->size()), length);
        };
        if (resources->readable(r.uri))
            resources->replace(std::move(r));
        else
            resources->add(std::move(r));
    }
};
Automation::Automation(Session &s, AutomationOptions o) : impl(std::make_unique<Impl>(s, std::move(o))) {}
Automation::~Automation() {
    stop();
}
void Automation::addHostOperation(cymcp::Operation operation) {
    if (std::this_thread::get_id() != impl->owner)
        throw cymcp::Error("WrongThread", "Register host operations on the editor thread");
    auto name = operation.name;
    if (!(name.starts_with("ui_") || name.starts_with("get_ui_") || name.starts_with("list_ui_")))
        throw cymcp::Error("InvalidOperation", "Editor extensions require a UI namespace");
    if (impl->hostHandlers.contains(name))
        throw cymcp::Error("DuplicateOperation", "Host operation already registered");
    auto handler = operation.handler;
    operation.handler = [this, name](const J &args, const cymcp::CallContext &context) {
        return impl->dispatch(name, args, context);
    };
    impl->publish(std::move(operation));
    impl->hostHandlers.emplace(name, std::move(handler));
}
void Automation::removeHostOperation(const std::string &name) {
    if (std::this_thread::get_id() != impl->owner)
        throw cymcp::Error("WrongThread", "Remove host operations on the editor thread");
    if (impl->hostHandlers.erase(name)) {
        impl->operations->remove(name);
        impl->categorized->remove(gatewayName(name));
    }
}
std::shared_ptr<cymcp::Registry> Automation::registry() const {
    return impl->operations;
}
std::shared_ptr<const cymcp::Registry> Automation::chatTools() const {
    return impl->options.compact || impl->options.codeMode || impl->options.documentation
               ? impl->exposed : impl->operations;
}
std::shared_ptr<cymcp::PerformanceMonitor> Automation::performance() const {
    return impl->monitor;
}
void Automation::allowChanges(bool value) {
    impl->writes = value;
}
bool Automation::changesAllowed() const {
    return !controlsOperations() || impl->writes;
}
cymcp::LocalAccessProfile Automation::accessProfile() const { return impl->options.accessProfile; }
bool Automation::controlsOperations() const {
    return cymcp::local_access_settings(accessProfile()).control_operations;
}
std::string Automation::connectionUrl() const { return impl->http ? impl->httpUrl : ""; }
void Automation::confirmDiscard(bool persistent) {
    impl->discardOnce = true;
    impl->discardAlways = persistent;
}
void Automation::pump() {
    if (std::this_thread::get_id() != impl->owner)
        throw cymcp::Error("WrongThread", "Pump must run on the editor thread");
    std::deque<std::function<void()>> work;
    {
        std::lock_guard lock(impl->mutex);
        work.swap(impl->pending);
    }
    for (auto &call : work)
        call();
    if (cymcp::Clock::now() >= impl->nextSnapshot) {
        impl->refresh();
        impl->nextSnapshot = cymcp::Clock::now() + std::chrono::milliseconds(500);
    }
}
void Automation::stop() {
    if (!impl || impl->stopping.exchange(true))
        return;
    impl->remoteCancellation.cancel();
    impl->server->cancel_all();
    impl->compactServer->cancel_all();
    {
        std::lock_guard lock(impl->mutex);
        impl->pending.clear();
    }
    stopHttp();
    if (impl->remoteFuture.valid())
        impl->remoteFuture.wait();
}
void Automation::serveStdio(bool compact) {
    LegacyInitialization compatibility;
    InputBuffer input(compatibility);
    OutputBuffer output(compatibility);
    std::istream in(&input);
    std::ostream out(&output);
    (compact ? impl->compactServer : impl->server)->serve_stdio(in, out, 4);
}
int Automation::startHttp(int port, const std::filesystem::path &file) {
    if (impl->http)
        throw cymcp::Error("Busy", "Local MCP server is already running");
    const auto access = cymcp::local_access_settings(accessProfile());
    auto token = access.require_token ? cymcp::random_token() : std::string{};
    auto handler = [this](const J &request, const cymcp::CallContext &context) {
            return request.contains("jsonrpc") ? impl->publicServer().handle(request, context)
                                               : cymcp::dispatch_app(*impl->operations, request, context);
        };
    cymcp::LocalMcpEndpoint mcp;
    mcp.name = "ShaderixFrame";
    // Match the version returned by McpServer's serverInfo.
    mcp.version = cymcp::version;
    mcp.requires_token = [required = access.require_token] { return required; };
    mcp.handler = [this](const J &request, const cymcp::CallContext &context) {
        return impl->publicServer().handle(request, context);
    };
    auto http = access.require_token
                    ? std::make_unique<cymcp::LocalHttpServer>(token, handler, 4,
                                                              cymcp::provider_message_limit, mcp)
                    : std::make_unique<cymcp::LocalHttpServer>(
                          cymcp::LocalHttpServer::UnauthenticatedLoopback{}, handler, 4,
                          cymcp::provider_message_limit, mcp);
    auto actual = http->start(port);
    auto path = file.empty() ? impl->options.privateDirectory /
                                   ("instance-" + std::to_string(GetCurrentProcessId()) + ".json")
                             : file;
    path = std::filesystem::absolute(path);
    if (std::filesystem::exists(path))
        throw cymcp::Error("FileExists", "Connection descriptor already exists; choose a new private file");
    if (!std::filesystem::exists(path.parent_path()))
        cymcp::private_directory(path.parent_path());
    auto url = "http://127.0.0.1:" + std::to_string(actual);
    J connection = {{"url", url}, {"gateway", chatTools() == impl->exposed}, {"code_mode", impl->options.codeMode},
                    {"access_profile", AutomationOptions::profileName(accessProfile())},
                    {"pid", GetCurrentProcessId()}};
    if (access.require_token) connection["token"] = token;
    auto text = connection.dump();
    auto temporary = path;
    temporary += L"." + sx::Widen(cymcp::random_token(16)) + L".pending";
    if (temporary.parent_path() != path.parent_path())
        throw cymcp::Error("UnsafePath", "Invalid connection descriptor staging path");
    try {
        auto stream = cymcp::open_private_output_file(temporary);
        if (fwrite(text.data(), 1, text.size(), stream.get()) != text.size() || fflush(stream.get()) != 0)
            throw cymcp::Error("FileError", "Cannot write private connection descriptor");
        stream.reset();
        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH))
            throw cymcp::Error("FileError",
                               "Cannot publish connection descriptor without replacing an existing file");
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
    impl->descriptor = path;
    impl->descriptorFingerprint = cymcp::sha256(text);
    impl->httpUrl = url + "/mcp";
    impl->http = std::move(http);
    return actual;
}
void Automation::stopHttp() {
    impl->http.reset();
    if (!impl->descriptor.empty()) {
        std::error_code error;
        try {
            if (cymcp::sha256_file(impl->descriptor) == impl->descriptorFingerprint)
                std::filesystem::remove(impl->descriptor, error);
        } catch (...) {
        }
        impl->descriptor.clear();
        impl->descriptorFingerprint.clear();
    }
}
const std::filesystem::path &Automation::connectionFile() const {
    return impl->descriptor;
}
J Automation::invoke(const std::string &name, const J &args, const cymcp::CallContext &c) {
    return impl->operations->invoke(name, args, c);
}
void Automation::discoverRemoteTools() {
    if (impl->remoteFuture.valid() &&
        impl->remoteFuture.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        throw cymcp::Error("Busy", "Remote discovery is running");
    impl->remoteFuture = std::async(std::launch::async, [this] {
        try {
            size_t added = 0;
            for (const auto &configured : impl->options.remoteServers) {
                auto alias = configured.at("id").get<std::string>();
                auto allowed = configured.value("allow_tools", std::vector<std::string>{});
                auto uris = configured.value("allow_resources", std::vector<std::string>{});
                if (allowed.empty() && uris.empty())
                    continue;
                cymcp::McpClientOptions options;
                options.max_cache_ttl = std::chrono::seconds(impl->options.cacheSeconds);
                options.performance = impl->monitor;
                std::shared_ptr<cymcp::McpClient> client;
                if (configured.contains("url")) {
                    auto env = configured.value("token_env", std::string{});
                    const char *token = env.empty() ? nullptr : std::getenv(env.c_str());
                    client = std::make_shared<cymcp::McpClient>(configured.at("url").get<std::string>(),
                                                                token ? token : "", options);
                } else {
                    cymcp::ProcessOptions process;
                    process.executable = sx::Utf8Path(configured.at("executable").get<std::string>());
                    process.arguments = configured.value("arguments", std::vector<std::string>{});
                    client = std::make_shared<cymcp::McpClient>(process, options);
                }
                client->connect(impl->remoteCancellation);
                if (impl->options.notifications) {
                    try {
                        client->start_notifications(
                            {{"toolsListChanged", true}, {"resourcesListChanged", true}},
                            impl->remoteCancellation);
                    } catch (const cymcp::Error &e) {
                        if (e.code != "Unsupported")
                            throw;
                    }
                }
                for (const auto &tool : client->list_tools(impl->remoteCancellation)) {
                    auto name = tool.at("name").get<std::string>();
                    if (std::find(allowed.begin(), allowed.end(), name) == allowed.end())
                        continue;
                    cymcp::Operation op;
                    op.name = "remote." + alias + "." + name;
                    op.description = tool.value("description", name);
                    op.input_schema = tool.at("inputSchema");
                    op.output_schema = {
                        {"type", "object"},
                        {"properties",
                         {{"remote",
                           {{"type", "object"},
                            {"properties",
                             {{"structuredContent", tool.value("outputSchema", J{{"type", "object"}})}}}}}}},
                        {"required", {"remote"}}};
                    op.read_only = tool.value("annotations", J::object()).value("readOnlyHint", false);
                    auto mutating = !op.read_only;
                    op.handler = [client, name, mutating](const J &args, const cymcp::CallContext &c) {
                        auto result = client->call_tool(name, args, c.cancellation);
                        if (mutating)
                            client->clear_cache();
                        if (result.value("isError", false))
                            throw cymcp::Error("RemoteToolError", result.value("content", J::array()).dump());
                        return J{{"remote", result}};
                    };
                    // Remote names cannot claim local read-only prefixes. Their mutation permission is
                    // explicit.
                    auto nameKey = op.name;
                    bool exists = false;
                    try {
                        impl->operations->describe(nameKey);
                        exists = true;
                    } catch (const cymcp::Error &) {
                    }
                    impl->publish(std::move(op), exists);
                    ++added;
                }
                if (!uris.empty()) {
                    auto accepted = std::make_shared<std::set<std::string>>(uris.begin(), uris.end());
                    auto guard = std::make_shared<std::mutex>();
                    cymcp::Operation op;
                    op.name = "remote." + alias + ".read_resource";
                    op.description = "Read only the host-selected remote resources and chunk links returned "
                                     "by those resources";
                    op.read_only = true;
                    op.input_schema = {{"type", "object"},
                                       {"properties", {{"uri", {{"type", "string"}}}}},
                                       {"required", {"uri"}},
                                       {"additionalProperties", false}};
                    op.output_schema = {{"type", "object"}};
                    op.handler = [client, accepted, guard](const J &args, const cymcp::CallContext &context) {
                        auto uri = args.at("uri").get<std::string>();
                        {
                            std::lock_guard lock(*guard);
                            if (!accepted->contains(uri))
                                throw cymcp::Error("AccessDenied",
                                                   "Remote resource is not selected by the host");
                        }
                        auto result = client->read_resource(uri, context.cancellation);
                        {
                            std::lock_guard lock(*guard);
                            auto add = [&](const J &object, const char *key) {
                                if (object.is_object() && object.contains(key) && object[key].is_string() &&
                                    accepted->size() < 10000)
                                    accepted->insert(object[key].get<std::string>());
                            };
                            if (result.contains("_meta"))
                                add(result["_meta"].value("com.cymcp/chunk", J::object()), "nextUri");
                            for (const auto &content : result.value("contents", J::array())) {
                                auto text = content.value("text", std::string{});
                                auto manifest = J::parse(text, nullptr, false);
                                if (manifest.is_object() &&
                                    manifest.value("type", std::string{}) == "cymcp.resource.v1")
                                    add(manifest, "firstUri");
                            }
                        }
                        return J{{"resource", result}};
                    };
                    bool exists = false;
                    try {
                        impl->operations->describe(op.name);
                        exists = true;
                    } catch (const cymcp::Error &) {
                    }
                    impl->publish(std::move(op), exists);
                    ++added;
                }
            }
            std::lock_guard lock(impl->remoteMutex);
            impl->remoteMessage = std::to_string(added) + " remote tools connected";
        } catch (const std::exception &e) {
            std::lock_guard lock(impl->remoteMutex);
            impl->remoteMessage = cymcp::redact_error_message(e.what());
        }
    });
}
std::string Automation::remoteStatus() const {
    std::lock_guard lock(impl->remoteMutex);
    return impl->remoteMessage;
}
} // namespace sf
