#include "parser/UrlListParser.h"
#include <nlohmann/json.hpp>

namespace net_probe
{
    ErrorCode JsonUrlListParser::parse(const std::string &body, ParsedUrlList &out)
    {
        out.clear();
        try
        {
            auto j = nlohmann::json::parse(body);
            if (!j.is_object()) return ErrorCode::kParseFailed;
            for (auto it = j.begin(); it != j.end(); ++it)
            {
                if (!it.value().is_array()) continue;
                std::vector<std::string> urls;
                for (const auto &u: it.value())
                {
                    if (u.is_string()) urls.push_back(u.get<std::string>());
                }
                if (!urls.empty()) out[it.key()] = std::move(urls);
            }
        } catch (const nlohmann::json::exception &)
        {
            return ErrorCode::kParseFailed;
        }
        return ErrorCode::kOk;
    }

    ErrorCode UrlListParser::parse(const std::string &body, ParsedUrlList &out)
    {
        if (!parser_) return ErrorCode::kParseFailed;
        return parser_->parse(body, out);
    }
} // namespace net_probe
