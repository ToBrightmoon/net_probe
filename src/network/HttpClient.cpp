#include "network/HttpClient.h"
#include <hv/HttpClient.h>
#include <hv/HttpMessage.h>
#include <hv/hssl.h>
#include <chrono>

namespace net_probe
{
    int HttpClient::measureConnectTime(const std::string &url, int timeoutMs)
    {
        if (url.empty()) return -1;
        ::HttpRequest req;
        req.url = url;
        req.ParseUrl();
        if (req.host.empty()) return -1;
        int port = req.port > 0 ? req.port : (req.IsHttps() ? 443 : 80);
        int timeoutSec = timeoutMs > 0 ? (timeoutMs + 999) / 1000 : 10;
        int useHttps = req.IsHttps() ? 1 : 0;

        hv::HttpClient cli(req.host.c_str(), port, useHttps);
        if (useHttps)
        {
            hssl_ctx_opt_t opt = {0};
            opt.verify_peer = 0;
            opt.endpoint = HSSL_CLIENT;
            cli.newSslCtx(&opt);
        }
        auto start = std::chrono::steady_clock::now();
        int connfd = cli.connect(req.host.c_str(), port, useHttps, timeoutSec);
        auto end = std::chrono::steady_clock::now();
        if (connfd >= 0)
            cli.close();
        if (connfd < 0)
            return -1;
        return static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());
    }

    ErrorCode HttpClient::get(const std::string &url, int timeoutMs, HttpResponse &out)
    {
        hv::HttpClient cli;
        ::HttpRequest req;
        req.method = HTTP_GET;
        req.url = url;
        req.timeout = timeoutMs > 0 ? (timeoutMs + 999) / 1000 : 10;

        ::HttpResponse hvRes;
        auto start = std::chrono::steady_clock::now();
        int ret = cli.send(&req, &hvRes);
        auto end = std::chrono::steady_clock::now();
        out.elapsedMs = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

        if (ret != 0)
        {
            if (ret == -ETIMEDOUT || ret == -2)
                return ErrorCode::kNetworkTimeout;
            return ErrorCode::kNetworkRequestFailed;
        }

        out.statusCode = static_cast<int>(hvRes.status_code);
        out.body = hvRes.body;
        if (out.statusCode < 200 || out.statusCode >= 300)
            return ErrorCode::kNetworkRequestFailed;
        return ErrorCode::kOk;
    }
} // namespace net_probe
