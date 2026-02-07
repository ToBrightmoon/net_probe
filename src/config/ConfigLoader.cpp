#include "config/ConfigLoader.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace net_probe
{
    namespace
    {
        bool parseUrlCategory(const nlohmann::json &j, UrlCategoryConfig &out)
        {
            if (!j.contains("type") || !j["type"].is_string()) return false;
            out.type = j["type"].get<std::string>();
            if (j.contains("defaultUrls") && j["defaultUrls"].is_array())
            {
                for (const auto &u: j["defaultUrls"])
                {
                    if (u.is_string()) out.defaultUrls.push_back(u.get<std::string>());
                }
            }
            if (j.contains("timeoutMs") && j["timeoutMs"].is_number_integer())
                out.timeoutMs = j["timeoutMs"].get<int>();
            if (j.contains("probePath") && j["probePath"].is_string())
                out.probePath = j["probePath"].get<std::string>();
            if (j.contains("strategy") && j["strategy"].is_string())
                out.strategy = j["strategy"].get<std::string>();
            return true;
        }

        bool parseUrlListFetch(const nlohmann::json &j, UrlListFetchConfig &out)
        {
            if (!j.contains("url") || !j["url"].is_string()) return false;
            out.url = j["url"].get<std::string>();
            if (j.contains("retries") && j["retries"].is_number_integer())
                out.retries = j["retries"].get<int>();
            if (j.contains("timeoutMs") && j["timeoutMs"].is_number_integer())
                out.timeoutMs = j["timeoutMs"].get<int>();
            if (j.contains("signSecretKey") && j["signSecretKey"].is_string())
                out.signSecretKey = j["signSecretKey"].get<std::string>();
            if (j.contains("fetcher") && j["fetcher"].is_string())
                out.fetcher = j["fetcher"].get<std::string>();
            if (j.contains("parser") && j["parser"].is_string())
                out.parser = j["parser"].get<std::string>();
            return true;
        }
    } // namespace

    ErrorCode ConfigLoader::loadFromFile(const std::string &path)
    {
        std::ifstream f(path);
        if (!f.is_open()) return ErrorCode::kConfigLoadFailed;

        nlohmann::json j;
        try
        {
            f >> j;
        } catch (const nlohmann::json::exception &)
        {
            return ErrorCode::kConfigLoadFailed;
        }

        if (!j.is_object()) return ErrorCode::kConfigInvalid;

        if (j.contains("probeIntervalSeconds") && j["probeIntervalSeconds"].is_number_integer())
        {
            config_.probeIntervalSeconds = j["probeIntervalSeconds"].get<int>();
        }
        if (config_.probeIntervalSeconds <= 0) config_.probeIntervalSeconds = 60;

        if (j.contains("urlListFetch") && j["urlListFetch"].is_object())
        {
            if (!parseUrlListFetch(j["urlListFetch"], config_.urlListFetch))
                return ErrorCode::kConfigInvalid;
        }

        if (j.contains("urlCategories") && j["urlCategories"].is_array())
        {
            for (const auto &cat: j["urlCategories"])
            {
                UrlCategoryConfig c;
                if (parseUrlCategory(cat, c)) config_.urlCategories.push_back(std::move(c));
            }
        }

        if (j.contains("probePath") && j["probePath"].is_string())
            config_.probePath = j["probePath"].get<std::string>();
        if (config_.probePath.empty()) config_.probePath = "/_/ping";

        loaded_ = true;
        return ErrorCode::kOk;
    }
} // namespace net_probe
