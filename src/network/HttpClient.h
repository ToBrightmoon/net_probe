#pragma once

#include <cstdint>
#include <string>
#include "common/ErrorCode.h"

namespace net_probe
{
    struct HttpResponse
    {
        int statusCode{0};
        std::string body;
        int elapsedMs{0};
    };

    // RAII-friendly wrapper around libhv HTTP client for sync GET.
    class HttpClient
    {
    public:
        HttpClient() = default;

        ~HttpClient() = default;

        HttpClient(const HttpClient &) = delete;

        HttpClient &operator=(const HttpClient &) = delete;

        // GET url with timeout. Returns kOk on success (2xx), kNetworkTimeout on timeout,
        // kNetworkRequestFailed on other failure.
        ErrorCode get(const std::string &url, int timeoutMs, HttpResponse &out);

        /** Measure connection establishment time (TCP + TLS if HTTPS). Returns ms on success, -1 on failure. */
        int measureConnectTime(const std::string &url, int timeoutMs);
    };
} // namespace net_probe
