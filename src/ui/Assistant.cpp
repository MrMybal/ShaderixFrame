#include "ui/Assistant.h"
#include "ui/UiItems.h"
#include <commdlg.h>
#include <cyui/Core.h>
#include <imgui_stdlib.h>
#include <shellapi.h>
namespace sf {
namespace {
std::vector<std::filesystem::path> attachments() {
    if (auto path = takeAutomatedDialogPath()) {
        if (path->empty())
            throw cymcp::Error("PathRequired", automatedDialogError());
        return {sx::Utf8Path(*path)};
    }
    wchar_t path[32768]{};
    OPENFILENAMEW o{sizeof(o)};
    o.hwndOwner = GetActiveWindow();
    o.lpstrFilter = L"Attachments\0*.*\0\0";
    o.lpstrFile = path;
    o.nMaxFile = 32768;
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&o))
        return {path};
    return {};
}
std::string T(const char *text) {
    return cyui::trLabel(text);
}
std::string modelIdentifier(const cymcp::Json &row) {
    if (row.is_string())
        return row.get<std::string>();
    if (row.is_object())
        for (auto key : {"id", "model"})
            if (row.contains(key) && row[key].is_string())
                return row[key].get<std::string>();
    return {};
}
} // namespace
Assistant::Assistant(Automation &a, AutomationOptions o) : automation(a), options(std::move(o)) {
    try {
        auto saved = ModelHubSettings::load(options.configurationFile);
        hubService = cymcp::path_utf8(saved.serviceExecutable);
        hubEngine = cymcp::path_utf8(saved.engineExecutable);
        hubArguments = cymcp::Json(saved.engineArguments).dump();
    } catch (const std::exception &e) { hubUiError = cymcp::redact_error_message(e.what()); }
    cyui::registerTranslations(
        "fr",
        {{"Assistant", "Assistant"},
         {"Assistant settings", "Paramètres de l’assistant"},
         {"Detect providers", "Détecter les fournisseurs"},
         {"Provider ID", "Identifiant du fournisseur"},
         {"Model ID", "Identifiant du modèle"},
         {"Base URL", "URL de base"},
         {"Executable", "Exécutable"},
         {"Process arguments (JSON)", "Arguments du processus (JSON)"},
         {"API key environment variable", "Variable d’environnement de la clé API"},
         {"AI may use application tools", "L’IA peut utiliser les outils de l’application"},
         {"Allow application changes", "Autoriser les modifications de l’application"},
         {"Save conversation history", "Enregistrer l’historique de conversation"},
         {"History ID", "Identifiant de l’historique"},
         {"Context budget (KiB, 0 = off)", "Budget de contexte (Kio, 0 = désactivé)"},
         {"Connect / New chat", "Connecter / Nouveau chat"},
         {"Restore saved chat", "Restaurer le chat enregistré"},
         {"Reconnect", "Reconnecter"},
         {"Disconnect", "Déconnecter"},
         {"Start local MCP", "Démarrer le MCP local"},
         {"Stop local MCP", "Arrêter le MCP local"},
         {"Copy connection file path", "Copier le chemin du fichier de connexion"},
         {"Copy MCP address", "Copier l’adresse MCP"},
         {"MCP access profile (restart required)", "Profil d’accès MCP (redémarrage requis)"},
         {"Restart the application to apply the saved profile.", "Redémarrez l’application pour appliquer le profil enregistré."},
         {"Local controlled", "Local contrôlé"}, {"Token only", "Jeton seul"}, {"Protected", "Protégé"},
         {"Connect allowed remote tools", "Connecter les outils distants autorisés"},
         {"Configuration applies to the next connection.",
          "La configuration s’applique à la prochaine connexion."}},
        "Français");
    cymcp::ChatPanelOptions p;
    p.pick_attachments = attachments;
    p.open_settings = [this] { settings = true; };
    p.open_link = [](const std::string &url) {
        if (url.starts_with("https://") || url.starts_with("http://"))
            ShellExecuteW(GetActiveWindow(), L"open", sx::Widen(url).c_str(), nullptr, nullptr,
                          SW_SHOWNORMAL);
    };
    panel = std::make_unique<cymcp::ChatPanel>(controller, std::move(p));
    cyui::registerTranslations("fr",
                               {{"Models", "Modèles"},
                                {"Providers", "Fournisseurs"},
                                {"Advanced connection", "Connexion avancée"},
                                {"History and context", "Historique et contexte"},
                                {"Permissions", "Autorisations"},
                                {"Other applications", "Autres applications"},
                                {"Allow replacing unsaved project once",
                                 "Autoriser une fois le remplacement du projet non enregistré"},
                                {"Allow replacing once", "Autoriser un remplacement"}},
                               "Français");
    cyui::registerTranslations("fr", {
        {"Shared models (CyModelHub)", "Modèles partagés (CyModelHub)"},
        {"Search shared models", "Rechercher des modèles partagés"},
        {"Refresh catalogue", "Actualiser le catalogue"}, {"Previous page", "Page précédente"},
        {"Next page", "Page suivante"}, {"Shared model path", "Chemin du modèle partagé"},
        {"Use selected GGUF", "Utiliser le GGUF sélectionné"},
        {"Only text GGUF models can be loaded by this local engine.", "Ce moteur local peut charger uniquement les modèles GGUF texte."},
        {"Model files stay shared and read only.", "Les fichiers des modèles restent partagés et en lecture seule."},
        {"Model connection settings", "Réglages de connexion des modèles"},
        {"CyModelHub service executable (optional)", "Exécutable du service CyModelHub (facultatif)"},
        {"llama-server executable", "Exécutable llama-server"},
        {"Engine arguments (JSON)", "Arguments du moteur (JSON)"},
        {"Save model settings", "Enregistrer les réglages des modèles"},
        {"CyModelHub is unavailable. Install it or configure its service executable.", "CyModelHub est indisponible. Installez-le ou indiquez l’exécutable de son service."},
        {"Open official CyModelHub setup", "Ouvrir le setup officiel de CyModelHub"},
        {"Reading CyModelHub / starting the local engine...", "Lecture de CyModelHub / démarrage du moteur local…"},
        {"No shared models found.", "Aucun modèle partagé trouvé."},
        {"Loaded shared model", "Modèle partagé chargé"}
    }, "Français");
}
Assistant::~Assistant() {
    automation.stop();
    detectionCancellation.cancel();
    controller.cancel();
    if (detection.valid())
        detection.wait();
    panel.reset();
}
void Assistant::poll() {
    controller.poll();
    hub.poll();
    if (sharedPending && !hub.state().busy) {
        sharedPending = false;
        if (hub.state().error.empty() && hub.state().engineReady) {
            sharedModel = true;
            provider = "llama.cpp";
            selectedConfig = {};
            selectedModels = cymcp::Json::array();
            baseUrl = hub.engineUrl(); model.clear(); keyEnvironment.clear();
            executable.clear(); arguments = "[]";
            try { connect(false); }
            catch (const std::exception &e) { error = cymcp::redact_error_message(e.what()); }
        }
    }
    if (detection.valid() && detection.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try {
            connections = detection.get();
        } catch (const std::exception &e) {
            error = cymcp::redact_error_message(e.what());
        }
    }
}
void Assistant::connect(bool restore) {
    error.clear();
    cymcp::ChatConnection connection;
    connection.provider_id = provider;
    connection.model = model;
    connection.provider = selectedConfig;
    if (!baseUrl.empty())
        connection.provider.settings["base_url"] = baseUrl;
    if (!executable.empty())
        connection.provider.process.executable = sx::Utf8Path(executable);
    connection.provider.process.arguments = cymcp::parse_json(arguments).get<std::vector<std::string>>();
    if (!keyEnvironment.empty()) {
        auto key = std::getenv(keyEnvironment.c_str());
        connection.provider.api_key = key ? key : "";
    }
    if (sharedModel) {
        if (!hub.state().engineReady) throw cymcp::Error("ModelNotReady", "The shared model engine is not ready");
        connection.provider_id = "llama.cpp";
        connection.model.clear(); // use the exact alias returned by this engine's /v1/models
        connection.provider = {};
        connection.provider.settings["base_url"] = hub.engineUrl();
        connection.provider.api_key = hub.engineToken();
    }
    bool dynamicTools = false;
    for (const auto &row : providers->describe()) {
        if (row.at("id") != connection.provider_id) continue;
        const auto transport = row.value("transport", std::string{});
        dynamicTools = transport == "app-server-stdio" || transport.ends_with("sse") ||
                       transport == "chat-ndjson";
    }
    connection.provider.tools.reset();
    if (appTools) {
        if (dynamicTools) connection.provider.tools = automation.chatTools();
        else if (automation.connectionUrl().empty()) automation.startHttp();
        // Other CLI adapters use their configured native MCP connection. Never retry
        // a rejected attachment through another transport or weaken CLI permissions.
    }
    connection.provider.settings["deferred_tools"] = false; // already selected by the host gateway
    connection.system_prompt =
        "You assist inside ShaderixFrame. Use application tools to inspect and edit the actual current "
        "sequence. Read before editing. Respect refusals and preserve unsaved work. Never claim an action "
        "succeeded without its tool result. "
        "With a discovery gateway, use cy_tools_search (view categories or documentation), then "
        "cy_tools_describe and cy_tools_call with the returned categorized name. "
        "Use cy_tools_execute only when advertised; return only useful data. "
        "Discover UI commands and panels with ui.get_ui_state/ui.list_ui_commands. Use ui.ui_input only for "
        "visible controls lacking semantic operations, poll get_ui_input and inspect the resulting state. "
        "Use workspace clip-ID paths for nested drafts and apply them explicitly before final saving. "
        "Large results must be read using their resource handles; never "
        "replay a mutation to recover an expired result.";
    connection.automatic_model = true;
    connection.restore = restore;
    if (saveHistory || restore) {
        connection.history_directory = options.privateDirectory / "conversations";
        connection.history_id = historyId;
    }
    connection.context.max_bytes = size_t(std::max(0, contextKiB)) * 1024;
    connection.performance = automation.performance();
    controller.open(std::move(connection));
}
void Assistant::draw() {
    poll();
    if (settings) {
        ImGui::SetNextItemOpen(true);
        settings = false;
    }
    auto label = T("Assistant settings");
    if (ImGui::CollapsingHeader(label.c_str())) {
        ImGui::BeginChild(
            "AssistantConfiguration",
            {0, std::min(cyui::dp(340), std::max(cyui::dp(120), ImGui::GetContentRegionAvail().y * .55f))},
            ImGuiChildFlags_Borders);
        try {
            if (ImGui::Button(T("Detect providers").c_str()) &&
                (!detection.valid() ||
                 detection.wait_for(std::chrono::seconds(0)) == std::future_status::ready))
                detection = std::async(std::launch::async, [this] {
                    cymcp::CallContext context;
                    context.cancellation = detectionCancellation;
                    return providers->discover({}, context);
                });
            ImGui::SameLine();
            if (ImGui::Button("CyModelHub")) {
                hubWindow = true;
                if (!hub.state().busy) refreshHub();
            }
            for (auto &c : connections) {
                ImGui::PushID(c.provider_id.c_str());
                if (ImGui::Selectable((c.name + " (" + c.state + ")").c_str(), provider == c.provider_id)) {
                    sharedModel = false;
                    provider = c.provider_id;
                    selectedConfig = c.config;
                    keyEnvironment = c.api_key_env;
                    selectedModels = c.models;
                    baseUrl = selectedConfig.settings.value("base_url", std::string{});
                    executable = cymcp::path_utf8(selectedConfig.process.executable);
                    arguments = cymcp::Json(selectedConfig.process.arguments).dump();
                    model.clear();
                }
                ImGui::PopID();
            }
            auto field = [&](const char *caption, const char *id, std::string &value) {
                auto text = cyui::tr(caption);
                cyui::property(text.c_str(), text.c_str());
                ImGui::InputText(id, &value);
            };
            if (cyui::beginProperties("AssistantConnection")) {
                cyui::property(cyui::tr("Providers").c_str());
                if (ImGui::BeginCombo("##providers", provider.c_str())) {
                    for (const auto &row : providers->describe()) {
                        auto id = row.at("id").get<std::string>();
                        auto name = row.at("name").get<std::string>();
                        if (ImGui::Selectable(name.c_str(), provider == id)) {
                            sharedModel = false;
                            provider = id;
                            selectedConfig = {};
                            selectedModels = cymcp::Json::array();
                            const auto &defaults = row.at("defaults");
                            selectedConfig.settings = defaults.at("settings");
                            baseUrl = defaults.value("base_url", std::string{});
                            keyEnvironment = defaults.value("credential_env", std::string{});
                            executable.clear();
                            arguments = "[]";
                            model.clear();
                        }
                    }
                    ImGui::EndCombo();
                }
                ImGui::BeginDisabled(sharedModel);
                field("Model ID", "##model", model);
                cyui::property(cyui::tr("Models").c_str());
                if (ImGui::BeginCombo("##models", model.c_str())) {
                    const auto &models =
                        controller.state().provider_id == provider && controller.state().connected
                            ? controller.state().models
                            : selectedModels;
                    for (const auto &row : models) {
                        auto id = modelIdentifier(row);
                        if (!id.empty() && ImGui::Selectable(id.c_str(), model == id))
                            model = id;
                    }
                    ImGui::EndCombo();
                }
                field("Base URL", "##baseurl", baseUrl);
                ImGui::EndDisabled();
                cyui::endProperties();
            }
            ImGui::Checkbox(T("AI may use application tools").c_str(), &appTools);
            const std::pair<cymcp::LocalAccessProfile, const char *> profiles[] = {
                {cymcp::LocalAccessProfile::free, "Free"},
                {cymcp::LocalAccessProfile::local_controlled, "Local controlled"},
                {cymcp::LocalAccessProfile::token_only, "Token only"},
                {cymcp::LocalAccessProfile::protected_access, "Protected"}};
            const char *selected = "Free";
            std::optional<cymcp::LocalAccessProfile> requestedProfile;
            for (const auto &[value, name] : profiles)
                if (value == options.accessProfile) selected = name;
            auto profileLabel = cyui::tr("MCP access profile (restart required)");
            ImGui::TextWrapped("%s", profileLabel.c_str());
            ImGui::SetNextItemWidth(-1);
            auto profileId = ImGui::GetID("##mcp-access-profile");
            bool profileOpen = ImGui::BeginCombo("##mcp-access-profile", cyui::tr(selected).c_str());
            // BeginCombo has no ItemInfo hook in this ImGui revision; expose its real label.
            if (GImGui->TestEngineHookItems)
                ImGuiTestEngineHook_ItemInfo(GImGui, profileId, profileLabel.c_str(), 0);
            if (profileOpen) {
                for (const auto &[value, name] : profiles) {
                    if (ImGui::Selectable(T(name).c_str(), value == options.accessProfile)) {
                        if (automatedUiInput() && automation.controlsOperations())
                            rejectAutomatedUiAction("AccessDenied", "MCP profile changes require the user's own action");
                        else
                            requestedProfile = value;
                    }
                }
                ImGui::EndCombo();
            }
            if (requestedProfile) {
                options.saveProfile(*requestedProfile);
                options.accessProfile = *requestedProfile;
            }
            if (options.accessProfile != automation.accessProfile())
                ImGui::TextWrapped("%s", cyui::tr("Restart the application to apply the saved profile.").c_str());
            bool writes = automation.changesAllowed();
            ImGui::BeginDisabled(!automation.controlsOperations());
            if (ImGui::Checkbox(T("Allow application changes").c_str(), &writes)) {
                if (automatedUiInput() && writes)
                    rejectAutomatedUiAction("AccessDenied",
                                            "Application write access requires the user's own action");
                else
                    automation.allowChanges(writes);
            }
            ImGui::EndDisabled();
            {
                cyui::ScopedDisabled disabled(controller.state().busy);
                if (cyui::primaryButton(T("Connect / New chat").c_str()))
                    connect(false);
                if (ImGui::Button(T("Restore saved chat").c_str()))
                    connect(true);
                if (ImGui::Button(T("Reconnect").c_str()))
                    controller.reconnect();
                ImGui::SameLine();
                if (ImGui::Button(T("Disconnect").c_str())) {
                    controller.disconnect();
                }
            }
            if (ImGui::CollapsingHeader(T("Advanced connection").c_str()) &&
                cyui::beginProperties("AssistantAdvanced")) {
                field("Provider ID", "##provider-id", provider);
                field("Executable", "##executable", executable);
                field("Process arguments (JSON)", "##arguments", arguments);
                field("API key environment variable", "##key-env", keyEnvironment);
                cyui::endProperties();
            }
            if (ImGui::CollapsingHeader(T("History and context").c_str())) {
                ImGui::Checkbox(T("Save conversation history").c_str(), &saveHistory);
                if (cyui::beginProperties("AssistantHistory")) {
                    field("History ID", "##history", historyId);
                    cyui::property(cyui::tr("Context budget (KiB, 0 = off)").c_str(),
                                   cyui::tr("Context budget (KiB, 0 = off)").c_str());
                    ImGui::InputInt("##context-kib", &contextKiB);
                    contextKiB = std::clamp(contextKiB, 0, 1024 * 1024);
                    cyui::endProperties();
                }
            }
            if (automation.controlsOperations() && ImGui::CollapsingHeader(T("Permissions").c_str())) {
                ImGui::TextWrapped("%s", cyui::tr("Allow replacing unsaved project once").c_str());
                if (ImGui::Button(T("Allow replacing once").c_str())) {
                    if (automatedUiInput())
                        rejectAutomatedUiAction(
                            "ConfirmationRequired",
                            "Replacing unsaved work requires the user's own confirmation");
                    else
                        automation.confirmDiscard();
                }
            }
            if (automation.connectionFile().empty()) {
                if (ImGui::Button(T("Start local MCP").c_str()))
                    automation.startHttp();
            } else {
                if (ImGui::Button(T("Stop local MCP").c_str()))
                    automation.stopHttp();
                ImGui::SameLine();
                if (ImGui::Button(T("Copy connection file path").c_str()))
                    ImGui::SetClipboardText(cymcp::path_utf8(automation.connectionFile()).c_str());
                ImGui::TextWrapped("%s", automation.connectionUrl().c_str());
                if (ImGui::Button(T("Copy MCP address").c_str()))
                    ImGui::SetClipboardText(automation.connectionUrl().c_str());
            }
            if (ImGui::CollapsingHeader(T("Other applications").c_str())) {
                if (ImGui::Button(T("Connect allowed remote tools").c_str()))
                    automation.discoverRemoteTools();
                ImGui::TextWrapped("%s", automation.remoteStatus().c_str());
            }
            ImGui::TextWrapped("%s", cyui::tr("Configuration applies to the next connection.").c_str());
        } catch (const std::exception &e) {
            error = cymcp::redact_error_message(e.what());
        }
        ImGui::EndChild();
    }
    if (!error.empty())
        cyui::callout(cyui::Tone::error, error.c_str());
    panel->draw("ShaderixFrameChat");
    if (hubWindow) drawHub();
}
ModelHubSettings Assistant::hubSettings() const {
    ModelHubSettings result;
    result.serviceExecutable = sx::Utf8Path(hubService);
    result.engineExecutable = sx::Utf8Path(hubEngine);
    result.engineArguments = cymcp::parse_json(hubArguments, 65536).get<std::vector<std::string>>();
    return result;
}
void Assistant::refreshHub() {
    try {
        hubUiError.clear();
        ModelHubSettings service;
        service.serviceExecutable = sx::Utf8Path(hubService);
        hub.configure(service);
        cymodelhub::Query query;
        query.text = hubSearch; query.offset = hubPage * 100;
        hub.refresh(query);
    } catch (const std::exception &e) { hubUiError = cymcp::redact_error_message(e.what()); }
}
void Assistant::drawHub() {
    ImGui::SetNextWindowSize(cyui::dp(640, 590), ImGuiCond_Appearing);
    if (ImGui::Begin(T("Shared models (CyModelHub)").c_str(), &hubWindow)) {
        const auto &state = hub.state();
        ImGui::TextWrapped("%s", cyui::tr("Model files stay shared and read only.").c_str());
        ImGui::InputTextWithHint("##hub-search", cyui::tr("Search shared models").c_str(), &hubSearch);
        ImGui::BeginDisabled(state.busy);
        if (ImGui::Button(T("Refresh catalogue").c_str())) { hubPage = 0; refreshHub(); }
        ImGui::SameLine();
        ImGui::BeginDisabled(hubPage == 0);
        if (ImGui::Button(T("Previous page").c_str())) { --hubPage; refreshHub(); }
        ImGui::EndDisabled(); ImGui::SameLine();
        ImGui::BeginDisabled((hubPage + 1) * 100 >= state.total);
        if (ImGui::Button(T("Next page").c_str())) { ++hubPage; refreshHub(); }
        ImGui::EndDisabled();
        ImGui::EndDisabled();
        if (state.busy) ImGui::TextWrapped("%s", cyui::tr("Reading CyModelHub / starting the local engine...").c_str());
        if (ImGui::BeginChild("HubCatalogue", {0, cyui::dp(170)}, ImGuiChildFlags_Borders)) {
            for (const auto &item : state.models) {
                ImGui::PushID(item.id.c_str());
                auto label = item.name + " / " + item.format + "###model";
                if (ImGui::Selectable(label.c_str(), hubSelected == item.id)) hubSelected = item.id;
                ImGui::PopID();
            }
            if (state.models.empty() && !state.busy)
                ImGui::TextWrapped("%s", cyui::tr("No shared models found.").c_str());
        }
        ImGui::EndChild();
        const cymodelhub::Model *selected = nullptr;
        for (const auto &item : state.models) if (item.id == hubSelected) selected = &item;
        std::string sharedPath = selected ? cymcp::path_utf8(selected->path) : "";
        ImGui::TextUnformatted(cyui::tr("Shared model path").c_str());
        ImGui::InputText("##hub-path", &sharedPath, ImGuiInputTextFlags_ReadOnly);
        const bool compatible = selected && selected->format == "gguf" && selected->type == "model" &&
                                selected->modality == "text" && !selected->missing && !selected->unsafe;
        ImGui::BeginDisabled(state.busy || controller.state().busy || !compatible);
        if (cyui::primaryButton(T("Use selected GGUF").c_str())) {
            try {
                auto settings = hubSettings(); hub.configure(settings);
                sharedPending = hub.load(selected->id, settings, options.privateDirectory / "local-engine");
                hubUiError.clear();
            } catch (const std::exception &e) { hubUiError = cymcp::redact_error_message(e.what()); }
        }
        ImGui::EndDisabled();
        if (selected && !compatible)
            ImGui::TextWrapped("%s", cyui::tr("Only text GGUF models can be loaded by this local engine.").c_str());
        if (state.engineReady) {
            ImGui::TextUnformatted(cyui::tr("Loaded shared model").c_str());
            ImGui::TextWrapped("%s", cymcp::path_utf8(state.loadedPath).c_str());
        }
        if (ImGui::CollapsingHeader(T("Model connection settings").c_str())) {
            ImGui::BeginDisabled(state.busy);
            auto field = [&](const char *label, const char *id, std::string &value) {
                ImGui::TextUnformatted(cyui::tr(label).c_str());
                ImGui::SetNextItemWidth(-1); ImGui::InputText(id, &value);
            };
            field("CyModelHub service executable (optional)", "##hub-service", hubService);
            field("llama-server executable", "##hub-engine", hubEngine);
            field("Engine arguments (JSON)", "##hub-arguments", hubArguments);
            if (ImGui::Button(T("Save model settings").c_str())) {
                try { hubSettings().save(options.configurationFile); hubUiError.clear(); }
                catch (const std::exception &e) { hubUiError = cymcp::redact_error_message(e.what()); }
            }
            ImGui::EndDisabled();
        }
        if (!hubUiError.empty()) cyui::callout(cyui::Tone::error, hubUiError.c_str());
        if (!state.error.empty()) cyui::callout(cyui::Tone::error, (state.errorCode + ": " + state.error).c_str());
        if (state.errorCode == "ServiceUnavailable") {
            ImGui::TextWrapped("%s", cyui::tr("CyModelHub is unavailable. Install it or configure its service executable.").c_str());
            if (ImGui::Button(T("Open official CyModelHub setup").c_str()))
                ShellExecuteW(GetActiveWindow(), L"open", sx::Widen(ModelHub::setupUrl).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
    }
    ImGui::End();
}
} // namespace sf
