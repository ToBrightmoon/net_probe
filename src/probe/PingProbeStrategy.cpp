#include "probe/PingProbeStrategy.h"
#include "network/HttpClient.h"

namespace net_probe
{
    namespace
    {
        std::string trimTrailingSlash(std::string s)
        {
            while (!s.empty() && s.back() == '/') s.pop_back();
            return s;
        }

        std::string buildProbeUrl(const std::string &baseUrl, const std::string &path)
        {
            std::string base = trimTrailingSlash(baseUrl);
            if (path.empty() || path[0] != '/') return base + "/_/ping";
            return base + path;
        }
    } // namespace

    PingProbeStrategy::PingProbeStrategy(std::string probePath) : probePath_(std::move(probePath))
    {
        if (probePath_.empty()) probePath_ = "/_/ping";
    }

    ErrorCode PingProbeStrategy::probe(const std::vector<std::string> &urls, int timeoutMs,
                                       std::vector<ProbeResult> &results)
    {
        HttpClient client;
        results.clear();
        results.reserve(urls.size());
        for (const auto &url: urls)
        {
            std::string probeUrl = buildProbeUrl(url, probePath_);
            int latencyMs = client.measureConnectTime(probeUrl, timeoutMs);
            if (latencyMs < 0)
            {
                HttpResponse resp;
                if (client.get(probeUrl, timeoutMs, resp) == ErrorCode::kOk)
                    latencyMs = resp.elapsedMs;
            }
            ProbeResult pr;
            pr.url = url;
            pr.latencyMs = latencyMs;
            results.push_back(pr);
        }
        return ErrorCode::kOk;
    }
} // namespace net_probe
