#include <cymcp/resources.hpp>
#ifdef CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif
#include <iostream>
#include <stdexcept>
using J = cymcp::Json;
void check(bool valid) { if (!valid) throw std::runtime_error("Portable gateway contract failed"); }
int main() {
    try {
        auto operations = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
        int calls = 0;
        operations->add({"project.inspect", "Inspect a portable project", {{"type", "object"}},
            {{"type", "object"}}, true, [&](const J &, const auto &context) {
                context.cancellation.check(); ++calls;
                return J{{"first", "match one"}, {"second", "match two"}};
            }});
        cymcp::ToolGatewayOptions options;
        cymcp::DocumentationLink guide;
        guide.id = "ai"; guide.title = "Agent guide"; guide.uri = "app://documentation/ai";
        guide.kind = "ai"; guide.format = "markdown";
        options.documentation.push_back(guide);
        cymcp::ToolGateway gateway(operations, options);
        auto tools = gateway.tools();
        check(tools->invoke("cy_tools_search", {{"view", "categories"}}).at("total_functions") == 1);
        check(tools->invoke("cy_tools_search", {{"category", "project"}}).at("tools").size() == 1);
        check(!tools->invoke("cy_tools_search", {{"view", "documentation"}})
                    .at("documentation").at(0).at("readable").get<bool>());
        auto filtered = tools->invoke("cy_tools_call", {{"name", "project.inspect"},
            {"grep", {{"text", "match"}, {"limit", 1}, {"context_lines", 1}}}});
        auto next = tools->invoke("cy_resources_grep", {{"uri", filtered.at("resource").at("uri")},
            {"text", "match"}, {"limit", 1}, {"context_lines", 1}, {"cursor", filtered.at("nextCursor")}});
        check(next.at("matches").size() == 1 && calls == 1);
#ifdef CYMCP_HAS_CODE_MODE
        cymcp::CodeModeOptions codeOptions; codeOptions.gateway = options;
        cymcp::CodeModeGateway code(operations, codeOptions, gateway.resources());
        auto result = code.execute("const a=await tools.call('project.inspect',{}); const b=await tools.call('project.inspect',{}); return {first:a.first,second:b.second};");
        check(result.at("calls") == 2 && result.at("result").size() == 2 && calls == 3);
#endif
        std::cout << "Portable categories/documentation/native grep/embedded chain passed\n";
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
