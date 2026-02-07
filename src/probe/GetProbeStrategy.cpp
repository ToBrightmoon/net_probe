#include "probe/GetProbeStrategy.h"
#include "network/HttpClient.h"

namespace net_probe
{
    ErrorCode GetProbeStrategy::probe(const std::vector<std::string> &urls, int timeoutMs,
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
} // namespace net_probe
