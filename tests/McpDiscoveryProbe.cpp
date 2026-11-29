#include <cymcp/mcp.hpp>
#include <iostream>

// Exercise the SDK's actual bounded probe against a separately running editor.
int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    try {
        auto found = cymcp::probe_local_mcp(argv[1], {}, std::chrono::seconds(3));
        const char *status = "unverified";
        if (found.status == cymcp::LocalMcpStatus::active)
            status = "active";
        else if (found.status == cymcp::LocalMcpStatus::authentication_required)
            status = "authentication_required";
        std::cout << cymcp::Json{{"status", status}, {"name", found.name},
                                {"version", found.version}, {"advertised", found.advertised}}
                         .dump()
                  << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << cymcp::redact_error_message(error.what()) << '\n';
        return 1;
    }
}
