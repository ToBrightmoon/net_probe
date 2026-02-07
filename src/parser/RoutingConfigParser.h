#pragma once

#include "common/ErrorCode.h"
#include "parser/IUrlListParser.h"

namespace net_probe
{
    class RoutingConfigParser : public IUrlListParser
    {
    public:
        ErrorCode parse(const std::string &body, ParsedUrlList &out) override;
    };
} // namespace net_probe
