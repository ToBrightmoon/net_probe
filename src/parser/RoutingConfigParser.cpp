#include "parser/RoutingConfigParser.h"
#include "log/Logger.h"
#include <nlohmann/json.hpp>
#include <algorithm>

namespace net_probe
{
    namespace
    {
        std::string trimTrailingSlash(std::string s)
        {
            while (!s.empty() && s.back() == '/') s.pop_back();
            return s;
        }
    } // namespace

    ErrorCode RoutingConfigParser::parse(const std::string &body, ParsedUrlList &out)
    {
        out.clear();
        try
        {
            auto j = nlohmann::json::parse(body);
            if (!j.contains("pools") || !j["pools"].is_array())
            {
                NET_PROBE_LOG_WARN("RoutingConfigParser: 'pools' missing or not array");
                return ErrorCode::kParseFailed;
            }
            for (const auto &pool: j["pools"])
            {
                if (!pool.is_object() || !pool.contains("type") || !pool["type"].is_string()) continue;
                std::string type = pool["type"].get<std::string>();
                if (!pool.contains("items") || !pool["items"].is_array()) continue;

                struct Item
                {
                    std::string host;
                    int priority{0};
                };
                std::vector<Item> items;
                for (const auto &it: pool["items"])
                {
                    if (!it.is_object() || !it.contains("host") || !it["host"].is_string()) continue;
                    Item e;
                    e.host = trimTrailingSlash(it["host"].get<std::string>());
                    if (it.contains("priority") && it["priority"].is_number_integer())
                        e.priority = it["priority"].get<int>();
                    items.push_back(std::move(e));
                }
                std::sort(items.begin(), items.end(), [](const Item &a, const Item &b)
                {
                    return a.priority < b.priority;
                });
                std::vector<std::string> hosts;
                hosts.reserve(items.size());
                for (const auto &e: items) hosts.push_back(e.host);
                if (!hosts.empty()) out[type] = std::move(hosts);
            }
        } catch (const nlohmann::json::exception &e)
        {
            NET_PROBE_LOG_WARN("RoutingConfigParser: {}", e.what());
            return ErrorCode::kParseFailed;
        }
        return ErrorCode::kOk;
    }
} // namespace net_probe
