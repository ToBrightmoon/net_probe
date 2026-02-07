#include "fetcher/DefaultUrlListFetcher.h"
#include "log/Logger.h"
#include "network/HttpClient.h"
#include <chrono>
#include <openssl/sha.h>

namespace net_probe
{
    namespace
    {
        std::string sha256Hex(const unsigned char *data, size_t len)
        {
            unsigned char hash[SHA256_DIGEST_LENGTH];
            SHA256(data, len, hash);
            static const char hex[] = "0123456789abcdef";
            std::string out;
            out.reserve(SHA256_DIGEST_LENGTH * 2);
            for (size_t i = 0; i < SHA256_DIGEST_LENGTH; i++)
            {
                out.push_back(hex[hash[i] >> 4]);
                out.push_back(hex[hash[i] & 15]);
            }
            return out;
        }

        std::string buildRequestUrl(const std::string &baseUrl, const std::string &signSecretKey)
        {
            if (signSecretKey.empty()) return baseUrl;
            auto now = std::chrono::system_clock::now();
            auto sec = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
            std::string expiresStr = std::to_string(sec);
            std::string toHash = expiresStr + signSecretKey;
            std::string signHex = sha256Hex(reinterpret_cast<const unsigned char *>(toHash.data()), toHash.size());
            char sep = (baseUrl.find('?') != std::string::npos) ? '&' : '?';
            return baseUrl + sep + "expires=" + expiresStr + "&sign=" + signHex;
        }
    } // namespace

    DefaultUrlListFetcher::DefaultUrlListFetcher(UrlListFetchConfig config) : config_(std::move(config))
    {
    }

    ErrorCode DefaultUrlListFetcher::fetch(std::string &body, const UrlListFetcherContext *ctx)
    {
        body.clear();
        if (config_.url.empty()) return ErrorCode::kOk;

        std::string requestUrl = buildRequestUrl(config_.url, config_.signSecretKey);
        NET_PROBE_LOG_INFO("fetching url list from {}", config_.url);
        HttpClient client;
        HttpResponse resp;
        int retries = config_.retries;
        ErrorCode ec = ErrorCode::kNetworkRequestFailed;
        while (retries > 0)
        {
            if (ctx && ctx->running && !*ctx->running) return ErrorCode::kNetworkRequestFailed;
            ec = client.get(requestUrl, config_.timeoutMs, resp);
            if (ec == ErrorCode::kOk) break;
            retries--;
        }
        if (ec != ErrorCode::kOk)
        {
            NET_PROBE_LOG_WARN("fetch url list failed: {}", errorCodeToString(ec));
            return ec;
        }
        body = std::move(resp.body);
        return ErrorCode::kOk;
    }
} // namespace net_probe
