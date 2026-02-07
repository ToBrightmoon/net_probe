#pragma once

#include <string>
#include "common/ErrorCode.h"

namespace net_probe
{
    /** Optional: pass to fetcher for runtime control (e.g. stop flag). */
    struct UrlListFetcherContext
    {
        bool *running{nullptr}; // if non-null, fetcher may check *running and abort
    };

    /**
     * Pluggable: how to obtain the raw URL list content (HTTP, file, gRPC, etc.).
     * Parser is separate (IUrlListParser) and turns body into category -> urls.
     */
    class IUrlListFetcher
    {
    public:
        virtual ~IUrlListFetcher() = default;

        /** Fetch raw content into body. Returns kOk on success. */
        virtual ErrorCode fetch(std::string &body, const UrlListFetcherContext *ctx = nullptr) = 0;
    };
} // namespace net_probe
