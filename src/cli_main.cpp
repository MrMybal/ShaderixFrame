#include "platform/Entry.h"
#include "core/Json.h"
#include "mcp/Cli.h"
#include "mcp/Insight.h"
// The shell API needs Windows types before its declarations.
// clang-format off
#include <windows.h>
#include <shellapi.h>
// clang-format on
int SF_WMAIN(int argc, wchar_t **argv) {
    sf::InsightSession insight;
    CYMCP_INSIGHT_THREAD_NAME("ShaderixFrame/CLI");
    std::vector<std::string> arguments;
    for (int i = 1; i < argc; ++i)
        arguments.push_back(sx::Narrow(argv[i]));
    wchar_t executable[32768];
    GetModuleFileNameW(nullptr, executable, 32768);
    return sf::runCli(arguments, sx::Utf8Path(sx::Narrow(executable)).parent_path());
}
