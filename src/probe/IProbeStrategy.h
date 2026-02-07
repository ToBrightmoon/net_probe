#pragma once

#include <string>
#include <vector>
#include "common/ErrorCode.h"

namespace net_probe
{
    struct ProbeResult
    {
        std::string url;
        int latencyMs{0}; // < 0 means timeout/failure
    };

    class IProbeStrategy
    {
    public:
        virtual ~IProbeStrategy() = default;

        virtual ErrorCode probe(const std::vector<std::string> &urls, int timeoutMs,
                                std::vector<ProbeResult> &results) = 0;
    };
} // namespace net_probe
