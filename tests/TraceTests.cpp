#include <CyInsightLib/Trace.hpp>
#include <iostream>
#include <set>
#include <stdexcept>

static void check(bool valid, const char *message) {
    if (!valid) throw std::runtime_error(message);
}
struct Visitor : cyi::TraceVisitor {
    std::set<std::string> sites;
    std::set<uint32_t> threads;
    void Site(const cyi::SiteInfo &site) override { sites.insert(site.name); }
    void Event(const cyi::TraceEvent &event) override {
        threads.insert(event.thread);
        check(event.payload.empty(), "Application payload in trace");
        for (auto sentinel : {"sentinel", "private-gateway-owner", "example.invalid", "shaderixframe://",
                              "project.status", "ui_fixture", "await tools.call"})
            check(event.text.find(sentinel) == std::string::npos, "Private text in trace");
    }
};
int main(int argc, char **argv) {
    try {
        check(argc == 3, "Pass trace file and Code Mode flag");
        Visitor visitor;
        cyi::TraceSummary summary;
        std::string error;
        check(cyi::ReadTrace(argv[1], visitor, summary, error, false), error.c_str());
        check(summary.complete && !summary.dropped && !summary.oversized && !summary.scope_errors,
              "Incomplete or invalid capture");
        for (auto name : {"ShaderixFrame/Automation/Business", "CyMCP.Core/Registry::invoke",
                          "CyMCP.Core/ToolGateway::search", "CyMCP.Core/ToolGateway::documentation_page"})
            check(visitor.sites.contains(name), name);
        if (std::string(argv[2]) == "1")
            check(visitor.sites.contains("CyMCP.CodeMode/execute") &&
                  visitor.sites.contains("CyMCP.CodeMode/tools.call"), "Embedded bridge shares the session");
        check(visitor.threads.size() >= 2, "Main and native workers share one session");
        for (const auto &name : visitor.sites)
            check(name.find("sentinel") == std::string::npos && name.find("shaderixframe://") == std::string::npos,
                  "Dynamic trace label");
        std::cout << "Shared application/SDK capture: " << summary.events << " events; private payloads absent\n";
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
