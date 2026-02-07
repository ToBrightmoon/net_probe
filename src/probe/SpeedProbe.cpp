#include "probe/SpeedProbe.h"
#include "log/Logger.h"
#include "network/HttpClient.h"
#include <algorithm>

namespace net_probe
{
    namespace
    {
        class DefaultProbeStrategy : public IProbeStrategy
        {
        public:
            ErrorCode probe(const std::vector<std::string> &urls, int timeoutMs,
                            std::vector<ProbeResult> &results) override;
        };
    } // namespace

    ErrorCode SpeedProbe::probeCategory(const std::string &category, const std::vector<std::string> &urls,
                                        int timeoutMs)
    {
        if (urls.empty()) return ErrorCode::kOk;

        std::unique_ptr<IProbeStrategy> strategy;
        if (strategyFactory_)
        {
            strategy = strategyFactory_(category);
        }
        if (!strategy)
        {
            strategy = std::make_unique<DefaultProbeStrategy>();
        }

        std::vector<ProbeResult> results;
        ErrorCode ec = strategy->probe(urls, timeoutMs, results);
        if (ec != ErrorCode::kOk) return ec;

        std::sort(results.begin(), results.end(), [](const ProbeResult &a, const ProbeResult &b)
        {
            int la = a.latencyMs < 0 ? 999999 : a.latencyMs;
            int lb = b.latencyMs < 0 ? 999999 : b.latencyMs;
            return la < lb;
        });
        {
            std::lock_guard<std::mutex> lock(mutex_);
            resultsByCategory_[category] = std::move(results);
            NET_PROBE_LOG_INFO("probe category {}: {} urls, best latency {} ms", category,
                               resultsByCategory_[category].size(),
                               resultsByCategory_[category].empty() ? -1 : resultsByCategory_[category][0].latencyMs);
        }
        return ErrorCode::kOk;
    }

    std::vector<std::string> SpeedProbe::getBestUrls(const std::string &category,
                                                     const std::string &excludeUrl) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = resultsByCategory_.find(category);
        if (it == resultsByCategory_.end()) return {};

        std::vector<std::string> out;
        for (const auto &r: it->second)
        {
            if (r.url != excludeUrl) out.push_back(r.url);
        }
        return out;
    }

    bool SpeedProbe::isCategoryAllFailed(const std::string &category) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = resultsByCategory_.find(category);
        if (it == resultsByCategory_.end()) return true;
        for (const auto &r: it->second)
        {
            if (r.latencyMs >= 0) return false;
        }
        return true;
    }

    namespace
    {
        ErrorCode DefaultProbeStrategy::probe(const std::vector<std::string> &urls, int timeoutMs,
                                              std::vector<ProbeResult> &results)
        {
            HttpClient client;
            results.clear();
            results.reserve(urls.size());
            for (const auto &url: urls)
            {
                HttpResponse resp;
                ErrorCode ec = client.get(url, timeoutMs, resp);
                ProbeResult pr;
                pr.url = url;
                pr.latencyMs = (ec == ErrorCode::kOk) ? resp.elapsedMs : -1;
                results.push_back(pr);
            }
            return ErrorCode::kOk;
        }
    } // namespace
} // namespace net_probe
