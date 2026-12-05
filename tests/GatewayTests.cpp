#include "mcp/Automation.h"
#include "mcp/Insight.h"
#include <fstream>
#include <iostream>

using J = cymcp::Json;
static void check(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
template<class F> void rejects(F call, const std::string &code = {}) {
    try { call(); } catch (const cymcp::Error &e) {
        check(code.empty() || e.code == code, e.what()); return;
    }
    throw std::runtime_error("Expected a rejected call");
}
int main(int argc, char **argv) {
    sf::InsightSession insight;
    try {
        const bool code = argc > 1 && std::string(argv[1]) == "code";
        const auto directory = std::filesystem::current_path() / "test-output" /
                               ("gateway-" + cymcp::random_token(16));
        std::filesystem::create_directories(directory);
        const auto guide = directory / "guide.md";
        { std::ofstream out(guide); out << "Private guide sentinel\n"; }
        sf::AutomationOptions options;
        options.privateDirectory = directory;
        options.accessProfile = cymcp::LocalAccessProfile::protected_access;
        options.codeMode = code;
        options.documentation = true;
        options.documentationDirectory = directory;
        options.documentationEntries = J::array({
            {{"id", "ai-guide"}, {"title", "Agent guide"}, {"kind", "ai"},
             {"format", "markdown"}, {"uri", "shaderixframe://documentation/ai"},
             {"mime_type", "text/markdown"}, {"local_file", "guide.md"}},
            {{"id", "manual"}, {"title", "Complete CyDoc manual"}, {"format", "cydoc"},
             {"uri", "file:///host/Documentation.html#/fr/welcome"}}});
        for (auto format : {"html", "pdf", "openapi", "custom"})
            options.documentationEntries.push_back({{"id", format}, {"title", format},
                {"uri", std::string("https://example.invalid/") + format}, {"format", format}});
        for (int i = 0; i < 21; ++i)
            options.documentationEntries.push_back({{"id", "extra-" + std::to_string(i)},
                {"title", "Extra manual"}, {"uri", "help+custom://manual/start"}});
        sf::Session session;
#ifndef CYMCP_HAS_CODE_MODE
        if (code) {
            rejects([&] { sf::Automation unavailable(session, options); }, "Unsupported");
            std::cout << "Code Mode unavailable: explicit Unsupported verified\n";
            return 0;
        }
#endif
        sf::Automation app(session, options);
        const auto tools = app.chatTools();
        check(tools->size() == (code ? 6 : 5), "Only gateway schemas at bootstrap");
        check(tools->describe().dump().find("example.invalid") == std::string::npos,
              "No documentation links in bootstrap");
        cymcp::CallContext owner;
        owner.principal = "private-gateway-owner";
        auto call = [&](const std::string &name, const J &args, cymcp::CallContext context = {}) {
            if (name != "cy_tools_call" && name != "cy_tools_execute")
                return tools->invoke(name, args, context);
            auto future = std::async(std::launch::async, [&, name, args, context] {
                return tools->invoke(name, args, context);
            });
            while (future.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
                app.pump();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            return future.get();
        };
        auto groups = call("cy_tools_search", {{"view", "categories"}});
        check(groups.at("total_functions") == app.registry()->size(), "All operations remain discoverable");
        size_t count = 0;
        for (const auto &group : groups.at("categories")) {
            const auto category = group.at("name").get<std::string>();
            J request = {{"category", category}};
            size_t found = 0;
            do {
                const auto page = call("cy_tools_search", request);
                for (const auto &tool : page.at("tools")) {
                    check(tool.at("category") == category && !tool.contains("inputSchema"),
                          "Exact category filter returns metadata only");
                    const auto name = tool.at("name").get<std::string>();
                    const auto description = call("cy_tools_describe", {{"name", name}});
                    const auto original = name.substr(name.find('.') + 1);
                    check(description.at("inputSchema") == app.registry()->describe(original).at("inputSchema"),
                          "Preserve every original input schema");
                    check(description.at("outputSchema") == app.registry()->describe(original).at("outputSchema"),
                          "Preserve every original output schema");
                    ++found;
                }
                request["cursor"] = page.value("nextCursor", std::string{});
            } while (!request.at("cursor").get<std::string>().empty());
            check(found == group.at("functions"), "Category counts match all pages");
            count += found;
        }
        check(count == app.registry()->size(), "No missing or duplicate functions");
        check(call("cy_tools_search", {{"category", "missing"}}).at("tools").empty(), "Exact unknown category");
        std::filesystem::remove(guide);
        auto docs = call("cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}});
        check(docs.at("documentation").at(0).at("readable"), "Explicit lazy resource registered");
        rejects([&] { call("cy_resources_read", {{"uri", "shaderixframe://documentation/ai"}}); }, "FileError");
        { std::ofstream out(guide); out << "Private guide sentinel\n"; }
        check(call("cy_resources_read", {{"uri", "shaderixframe://documentation/ai"}}).dump()
                  .find("Private guide sentinel") != std::string::npos, "Read document only on demand");
        auto docPage = call("cy_tools_search", {{"view", "documentation"}});
        check(docPage.at("total_documents") == 27 && docPage.contains("nextCursor"), "Documentation pagination");
        check(call("cy_tools_search", {{"view", "documentation"}, {"cursor", docPage.at("nextCursor")}})
                  .at("documentation").size() == 7, "Second documentation page");
        check(!call("cy_tools_search", {{"view", "documentation"}, {"query", "cydoc"}})
                   .at("documentation").at(0).at("readable").get<bool>(), "CyDoc link is not implicitly fetched");
        rejects([&] { call("cy_tools_call", {{"name", "project.set_sequence"},
                    {"arguments", {{"name", "Forbidden"}}}}); }, "AccessDenied");
        app.allowChanges(true);
        rejects([&] { call("cy_tools_call", {{"name", "project.set_sequence"},
                    {"arguments", {{"width", "invalid"}}}}); }, "InvalidParameters");
        int executions = 0;
        cymcp::Operation op;
        op.name = "ui_fixture"; op.description = "Mutate once and return diagnostic lines";
        op.input_schema = {{"type", "object"}, {"additionalProperties", false}};
        op.output_schema = {{"type", "object"}};
        op.handler = [&](const J &, const cymcp::CallContext &context) {
            context.cancellation.check(); ++executions;
            return J{{"a", "before"}, {"b", "match 1"}, {"c", "after"}, {"d", "match 2"},
                     {"e", "match 3"}, {"f", "match 4"}, {"g", "match 5"}, {"h", "end"}};
        };
        app.addHostOperation(op);
        check(call("cy_tools_search", {{"category", "ui"}, {"query", "diagnostic lines"}})
                  .at("tools").size() == 1, "Host extension dynamically discoverable by description");
        const J filter = {{"text", "MATCH"}, {"ignore_case", true}, {"limit", 2}, {"context_lines", 1}};
        auto page = call("cy_tools_call", {{"name", "ui.ui_fixture"}, {"grep", filter}}, owner);
        const auto uri = page.at("resource").at("uri");
        check(page.at("matches").at(0).at("before").size() == 1 &&
              page.at("matches").at(0).at("after").size() == 1, "Native grep includes context");
        size_t matches = page.at("matches").size();
        while (page.contains("nextCursor")) {
            auto query = filter; query["uri"] = uri; query["cursor"] = page.at("nextCursor");
            page = call("cy_resources_grep", query, owner);
            matches += page.at("matches").size();
        }
        check(matches == 5 && executions == 1, "Pagination never replays mutation");
        rejects([&] { call("cy_resources_read", {{"uri", uri}}); });
        rejects([&] { auto bad = filter; bad["context_lines"] = 6;
                      call("cy_tools_call", {{"name", "ui.ui_fixture"}, {"grep", bad}}, owner); });
        check(executions == 1, "Invalid grep rejected before mutation");
        cymcp::CallContext cancelled; cancelled.cancellation.cancel();
        rejects([&] { call("cy_tools_call", {{"name", "ui.ui_fixture"}}, cancelled); }, "Cancelled");
        check(executions == 1, "Cancelled mutation never runs");
        if (code) {
            auto result = call("cy_tools_execute", {{"code", R"(
                await tools.call('project.set_sequence', {name: input.name});
                const state = await tools.call('project.status', {});
                const history = await tools.call('history.get_history', {});
                return {name: state.project.name, changes: history.past.length};
            )"}, {"input", {{"name", "Code chain sentinel"}}}}, owner);
            check(result.at("calls") == 3 && result.at("result").at("name") == "Code chain sentinel",
                  "Embedded chain uses actual project and returns selected fields only");
            app.allowChanges(false);
            auto denied = call("cy_tools_execute", {{"code", R"(
                try { await tools.call('project.set_sequence', {name:'Denied'}); }
                catch (e) { return e.code; }
            )"}}, owner);
            check(denied.at("result") == "AccessDenied", "Code Mode preserves policy");
            app.allowChanges(true);
            auto grep = call("cy_tools_execute", {{"code", R"(
                const page = await tools.call('ui.ui_fixture', {},
                    {grep:{text:'match', limit:1, context_lines:1}});
                const next = resources.grep({uri:page.resource.uri, text:'match', limit:1,
                    context_lines:1, cursor:page.nextCursor});
                return {first:page.matches[0].text, second:next.matches[0].text};
            )"}}, owner);
            check(grep.at("result").at("second").get<std::string>().find("match 2") != std::string::npos &&
                  executions == 2, "Grep before VM and retained pagination");
            auto globals = call("cy_tools_execute", {{"code", "return [typeof process,typeof require,typeof fetch,typeof std,typeof os];"}});
            check(globals.at("result") == J::array({"undefined", "undefined", "undefined", "undefined", "undefined"}),
                  "Embedded VM exposes no Node, shell or implicit host capabilities");
            cymcp::CallContext timeout;
            timeout.cancellation.deadline = cymcp::Clock::now() + std::chrono::milliseconds(40);
            rejects([&] { call("cy_tools_execute", {{"code", "while(true) {}"}}, timeout); });
            rejects([&] { call("cy_tools_execute", {{"code", "await tools.call('ui.ui_fixture', {}); throw new Error('stop');"}}, owner); });
            check(executions == 3, "Failed script never retries a completed mutation");
        }
        app.removeHostOperation("ui_fixture");
        check(call("cy_tools_search", {{"category", "ui"}}).at("tools").empty(), "Removed extension disappears");
        // Production defaults use the application folder, including moved paths with spaces.
        sf::AutomationOptions defaults;
        defaults.applicationDirectory = directory / "Application folder";
        defaults.privateDirectory = directory / "defaults-private";
        std::filesystem::create_directories(defaults.applicationDirectory / "Documentation");
        std::filesystem::create_directories(defaults.applicationDirectory / "docs");
        const auto automaticGuide = defaults.applicationDirectory / "Documentation/DocAI.md";
        { std::ofstream out(automaticGuide); out << "Automatic guide"; }
        { std::ofstream out(defaults.applicationDirectory / "docs/MCP.md"); out << "API reference"; }
        sf::Session defaultSession;
        sf::Automation defaultApp(defaultSession, defaults);
        auto defaultTools = defaultApp.chatTools();
#ifdef CYMCP_HAS_CODE_MODE
        check(defaults.codeMode && defaultTools->size() == 6, "Code Mode enabled by default when built");
        check(defaultTools->invoke("cy_tools_execute", {{"code", "return tools.search({view:'documentation',kind:'ai'}).documentation.length;"}})
                  .at("result") == 1, "Default embedded documentation discovery");
#else
        check(!defaults.codeMode && defaultTools->size() == 5, "No-Code build keeps native discovery enabled");
#endif
        std::filesystem::remove(automaticGuide);
        const auto automatic = defaultTools->invoke("cy_tools_search", {{"view", "documentation"}});
        check(automatic.at("total_documents") == 4, "Default AI guide, reference and bilingual CyDoc links");
        bool manual = false, readable = false;
        for (const auto &link : automatic.at("documentation")) {
            if (link.at("id") == "manual-fr")
                manual = link.at("uri").get<std::string>().find("%20") != std::string::npos &&
                         link.at("uri").get<std::string>().ends_with("#/fr/welcome");
            if (link.at("id") == "ai-guide") readable = link.at("readable");
        }
        check(manual && readable, "Application-relative documentation keeps encoded paths and readable resources");
        rejects([&] { defaultTools->invoke("cy_resources_read", {{"uri", "shaderixframe://documentation/ai-guide"}}); }, "FileError");
        // Full registry remains usable when all optional facilities are disabled.
        options.documentation = false; options.codeMode = false; options.compact = false;
        sf::Session legacySession;
        sf::Automation legacy(legacySession, options);
        check(legacy.chatTools()->size() == legacy.registry()->size(), "Full-schema compatibility mode");
        std::cout << "Gateway " << (code ? "with" : "without") << " Code Mode: discovery, categories, schemas, "
                     "lazy documentation, paged native grep, ownership, cancellation and policies passed\n";
    } catch (const std::exception &error) {
        std::cerr << cymcp::redact_error_message(error.what()) << '\n'; return 1;
    }
}
