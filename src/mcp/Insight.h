#pragma once
#include <cymcp/insight.hpp>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#include <cstdlib>
#include <cstdio>
#include <memory>
#endif

namespace sf {
// Construct before application objects; their workers are joined before capture stops.
class InsightSession {
#if CYMCP_INSIGHT_ENABLED
    std::unique_ptr<cyi::Session> session;
#endif
  public:
    InsightSession() noexcept {
#if CYMCP_INSIGHT_ENABLED
        try {
            const auto *file = std::getenv("SF_CYMCP_TRACE_FILE");
            if (!file || !*file) return;
            auto next = std::make_unique<cyi::Session>();
            cyi::Config config;
            config.file = file;
            config.live = false;
            config.max_threads = 128;
            config.events_per_thread = 4096;
            std::string error;
            if (next->Start(config, error)) session = std::move(next);
            else std::fputs("CyInsight capture could not start\n", stderr);
        } catch (...) { std::fputs("CyInsight capture could not start\n", stderr); }
#endif
    }
    ~InsightSession() {
#if CYMCP_INSIGHT_ENABLED
        if (session) session->Stop();
#endif
    }
    InsightSession(const InsightSession &) = delete;
    InsightSession &operator=(const InsightSession &) = delete;
};
}
