#pragma once

#include "config/ConfigLoader.h"
#include "fetcher/IUrlListFetcher.h"

namespace net_probe
{
    /** Default: HTTP GET to urlListFetch.url with retries and optional ?expires=&sign= (signSecretKey). */
    class DefaultUrlListFetcher : public IUrlListFetcher
    {
    public:
        explicit DefaultUrlListFetcher(UrlListFetchConfig config);

        ErrorCode fetch(std::string &body, const UrlListFetcherContext *ctx = nullptr) override;

    private:
        UrlListFetchConfig config_;
    };
} // namespace net_probe
