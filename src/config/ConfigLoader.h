#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "common/ErrorCode.h"

namespace net_probe
{
    struct UrlCategoryConfig
    {
        std::string type;
        std::vector<std::string> defaultUrls;
        int timeoutMs{5000};
        /** Override probe path for this category (e.g. "/_/ping"). Empty = use global probePath. */
        std::string probePath;
        /** Strategy name for this category (e.g. "ping", "get"). Empty = "ping". */
        std::string strategy;
    };

    struct UrlListFetchConfig
    {
        std::string url;
        int retries{3};
        int timeoutMs{10000};
        /** If non-empty, append ?expires=xxx&sign=xxx to request (sign = SHA256(expires + signSecretKey) hex). */
        std::string signSecretKey;
        /** Fetcher type name (e.g. "default"). Empty = "default". */
        std::string fetcher;
        /** Parser type name (e.g. "routing-config"). Empty = "routing-config". */
        std::string parser;
    };

    struct NetProbeConfig
    {
        std::vector<UrlCategoryConfig> urlCategories;
        int probeIntervalSeconds{60};
        UrlListFetchConfig urlListFetch;
        std::string probePath{"/_/ping"}; // path appended to each host for speed probe (e.g. /_/ping)
    };

    // RAII: load config once, immutable after load.
    class ConfigLoader
    {
    public:
        ConfigLoader() = default;

        ~ConfigLoader() = default;

        ConfigLoader(const ConfigLoader &) = delete;

        ConfigLoader &operator=(const ConfigLoader &) = delete;

        // Load from JSON file. Returns kOk on success.
        ErrorCode loadFromFile(const std::string &path);

        const NetProbeConfig &getConfig() const { return config_; }
        bool isLoaded() const { return loaded_; }

    private:
        NetProbeConfig config_;
        bool loaded_{false};
    };
} // namespace net_probe
