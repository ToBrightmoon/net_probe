#pragma once

#include <memory>
#include "common/ErrorCode.h"
#include "parser/IUrlListParser.h"
#include "parser/RoutingConfigParser.h"

namespace net_probe
{
    // Simple JSON: { "category1": ["url1","url2"], "category2": [...] }.
    class JsonUrlListParser : public IUrlListParser
    {
    public:
        ErrorCode parse(const std::string &body, ParsedUrlList &out) override;
    };

    // Wrapper: holds current parser (default: RoutingConfigParser for routing-config API).
    class UrlListParser
    {
    public:
        UrlListParser() = default;

        void setParser(std::unique_ptr<IUrlListParser> p) { parser_ = std::move(p); }
        IUrlListParser *getParser() { return parser_.get(); }

        ErrorCode parse(const std::string &body, ParsedUrlList &out);

    private:
        std::unique_ptr<IUrlListParser> parser_{std::make_unique<RoutingConfigParser>()};
    };
} // namespace net_probe
