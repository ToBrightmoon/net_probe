#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "common/ErrorCode.h"
#include "probe/IProbeStrategy.h"

namespace net_probe
{
    // Runs probe using a strategy per category; holds sorted URL list per type (fast first). Thread-safe.
    class SpeedProbe
    {
    public:
        using StrategyFactory = std::function<std::unique_ptr<IProbeStrategy>(const std::string &category)>;

        SpeedProbe() = default;

        void setStrategyFactory(StrategyFactory f) { strategyFactory_ = std::move(f); }

        // Probe URLs of one category; update internal sorted list (fast first).
        ErrorCode probeCategory(const std::string &category, const std::vector<std::string> &urls, int timeoutMs);

        // Get current best URL list for a category (fast first). excludeUrl is omitted from result.
        std::vector<std::string> getBestUrls(const std::string &category, const std::string &excludeUrl = "") const;

        // Check if all URLs in a category have failed (all timeouts).
        bool isCategoryAllFailed(const std::string &category) const;

    private:
        mutable std::mutex mutex_;
        std::unordered_map<std::string, std::vector<ProbeResult> > resultsByCategory_;
        StrategyFactory strategyFactory_;
    };
} // namespace net_probe
