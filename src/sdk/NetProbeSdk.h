#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <unordered_set>
#include "common/ErrorCode.h"
#include "config/ConfigLoader.h"
#include "fetcher/IUrlListFetcher.h"
#include "log/Logger.h"
#include "parser/UrlListParser.h"
#include "probe/SpeedProbe.h"
#include "timer/Timer.h"

namespace net_probe
{
    class NetProbeSdk
    {
    public:
        NetProbeSdk() = default;

        ~NetProbeSdk() { stop(); }

        NetProbeSdk(const NetProbeSdk &) = delete;

        NetProbeSdk &operator=(const NetProbeSdk &) = delete;

        ErrorCode start(const std::string &configPath);

        void stop();

        std::string getBestUrl(const std::string &category, const std::string &excludeUrl = "");

        void setUrlListFetcher(std::unique_ptr<IUrlListFetcher> fetcher);

        void setUrlListParser(std::unique_ptr<IUrlListParser> parser);

        void setProbeStrategyFactory(SpeedProbe::StrategyFactory factory);

    private:
        void fetchUrlList();

        void runProbeTask();

        ConfigLoader configLoader_;
        std::unique_ptr<IUrlListFetcher> urlListFetcher_;
        UrlListParser urlListParser_;
        SpeedProbe speedProbe_;
        Timer probeTimer_;
        std::mutex mutex_;
        ParsedUrlList currentUrlList_;
        std::unordered_set<std::string> degradedUrls_;  // URLs to deprioritise until next probe round
        bool running_{false};
    };
} // namespace net_probe
