#pragma once

#include <string>
#include "common/ErrorCode.h"
#include "probe/IProbeStrategy.h"

namespace net_probe
{
    /**
     * Probes each URL at path (e.g. /_/ping) and uses request elapsed time as latency.
     * Display URL (returned to user) is the original; probe URL = url + path (connection/TTFB proxy).
     */
    class PingProbeStrategy : public IProbeStrategy
    {
    public:
        explicit PingProbeStrategy(std::string probePath = "/_/ping");

        ErrorCode probe(const std::vector<std::string> &urls, int timeoutMs,
                        std::vector<ProbeResult> &results) override;

    private:
        std::string probePath_;
    };
} // namespace net_probe
