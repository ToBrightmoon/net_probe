#pragma once

#include "probe/IProbeStrategy.h"

namespace net_probe
{
    /** Probes by GET on the full URL (no path suffix). Uses elapsed time as latency. */
    class GetProbeStrategy : public IProbeStrategy
    {
    public:
        ErrorCode probe(const std::vector<std::string> &urls, int timeoutMs,
                        std::vector<ProbeResult> &results) override;
    };
} // namespace net_probe
