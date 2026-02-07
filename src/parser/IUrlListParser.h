#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "common/ErrorCode.h"

namespace net_probe
{
    // Parsed URL list: category -> list of URLs.
    using ParsedUrlList = std::unordered_map<std::string, std::vector<std::string> >;

    // Extensible: different servers may return different formats.
    class IUrlListParser
    {
    public:
        virtual ~IUrlListParser() = default;

        // Parse response body from URL-list endpoint into category -> urls.
        virtual ErrorCode parse(const std::string &body, ParsedUrlList &out) = 0;
    };
} // namespace net_probe
