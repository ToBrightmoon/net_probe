#include "sdk/NetProbeSdk.h"
#include "config/ConfigLoader.h"
#include "fetcher/DefaultUrlListFetcher.h"
#include "log/Logger.h"
#include "parser/IUrlListParser.h"
#include "registry/FactoryRegistry.h"

namespace net_probe
{
    ErrorCode NetProbeSdk::start(const std::string &configPath)
    {
        ErrorCode ec = configLoader_.loadFromFile(configPath);
        if (ec != ErrorCode::kOk)
        {
            NET_PROBE_LOG_ERROR("config load failed: {}", errorCodeToString(ec));
            return ec;
        }
        if (!configLoader_.isLoaded()) return ErrorCode::kConfigInvalid;

        const auto &cfg = configLoader_.getConfig();
        NET_PROBE_LOG_INFO("config loaded: {} categories, probe interval {} s", cfg.urlCategories.size(),
                           cfg.probeIntervalSeconds);

        FactoryRegistry &registry = FactoryRegistry::getDefault();

        if (!urlListFetcher_)
        {
            std::string fetcherName = cfg.urlListFetch.fetcher.empty() ? "default" : cfg.urlListFetch.fetcher;
            urlListFetcher_ = registry.createFetcher(fetcherName, cfg.urlListFetch);
            if (!urlListFetcher_)
                urlListFetcher_ = std::make_unique<DefaultUrlListFetcher>(cfg.urlListFetch);
        }

        std::string parserName = cfg.urlListFetch.parser.empty() ? "routing-config" : cfg.urlListFetch.parser;
        auto parser = registry.createParser(parserName);
        if (parser) urlListParser_.setParser(std::move(parser));

        speedProbe_.setStrategyFactory([cfg, &registry](const std::string &category)
        {
            std::string path = cfg.probePath;
            const UrlCategoryConfig *catPtr = nullptr;
            for (const auto &c: cfg.urlCategories)
            {
                if (c.type == category)
                {
                    catPtr = &c;
                    if (!c.probePath.empty()) path = c.probePath;
                    break;
                }
            }
            std::string strategyName = (catPtr && !catPtr->strategy.empty()) ? catPtr->strategy : "ping";
            return registry.createStrategy(strategyName, path, catPtr);
        });

        running_ = true;

        fetchUrlList();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (currentUrlList_.empty())
            {
                for (const auto &cat: cfg.urlCategories)
                {
                    currentUrlList_[cat.type] = cat.defaultUrls;
                }
            }
        }

        int intervalMs = cfg.probeIntervalSeconds * 1000;
        probeTimer_.start(intervalMs, [this]() { runProbeTask(); });

        NET_PROBE_LOG_INFO("net probe sdk started");
        return ErrorCode::kOk;
    }

    void NetProbeSdk::stop()
    {
        running_ = false;
        probeTimer_.stop();
        NET_PROBE_LOG_INFO("net probe sdk stopped");
    }

    std::string NetProbeSdk::getBestUrl(const std::string &category, const std::string &excludeUrl)
    {
        if (!excludeUrl.empty())
        {
            std::lock_guard<std::mutex> lock(mutex_);
            degradedUrls_.insert(excludeUrl);
        }
        auto urls = speedProbe_.getBestUrls(category, excludeUrl);
        if (urls.empty()) return {};
        std::string chosen;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (const auto &u : urls)
            {
                if (degradedUrls_.find(u) == degradedUrls_.end())
                {
                    chosen = u;
                    break;
                }
            }
        }
        return chosen.empty() ? urls.front() : chosen;
    }

    void NetProbeSdk::setUrlListFetcher(std::unique_ptr<IUrlListFetcher> fetcher)
    {
        if (fetcher) urlListFetcher_ = std::move(fetcher);
    }

    void NetProbeSdk::setUrlListParser(std::unique_ptr<IUrlListParser> parser)
    {
        if (parser) urlListParser_.setParser(std::move(parser));
    }

    void NetProbeSdk::setProbeStrategyFactory(SpeedProbe::StrategyFactory factory)
    {
        speedProbe_.setStrategyFactory(std::move(factory));
    }

    void NetProbeSdk::fetchUrlList()
    {
        if (!urlListFetcher_) return;

        std::string body;
        UrlListFetcherContext ctx;
        ctx.running = &running_;
        ErrorCode ec = urlListFetcher_->fetch(body, &ctx);
        if (ec != ErrorCode::kOk) return;

        ParsedUrlList parsed;
        ec = urlListParser_.parse(body, parsed);
        if (ec != ErrorCode::kOk)
        {
            NET_PROBE_LOG_WARN("parse url list failed: {}", errorCodeToString(ec));
            return;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        currentUrlList_ = std::move(parsed);
        NET_PROBE_LOG_INFO("url list updated: {} categories", currentUrlList_.size());
    }

    void NetProbeSdk::runProbeTask()
    {
        if (!running_) return;

        struct Task
        {
            std::string category;
            std::vector<std::string> urls;
            int timeoutMs;
        };
        std::vector<Task> toProbe;
        bool allFailed = true;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto &cfg = configLoader_.getConfig();
            for (const auto &cat: cfg.urlCategories)
            {
                auto it = currentUrlList_.find(cat.type);
                if (it == currentUrlList_.end() || it->second.empty()) continue;
                allFailed = false;
                toProbe.push_back({cat.type, it->second, cat.timeoutMs});
            }
        }
        for (const auto &[category, urls, timeoutMs]: toProbe)
        {
            speedProbe_.probeCategory(category, urls, timeoutMs);
        }

        if (allFailed)
        {
            NET_PROBE_LOG_WARN("all categories failed or empty; re-fetching url list");
            fetchUrlList();
        }
        else
        {
            const auto &cfg = configLoader_.getConfig();
            for (const auto &cat: cfg.urlCategories)
            {
                if (speedProbe_.isCategoryAllFailed(cat.type))
                {
                    NET_PROBE_LOG_WARN("category {} all failed; re-fetching url list", cat.type);
                    fetchUrlList();
                    break;
                }
            }
        }
        // Clear degraded set after each probe round so next round is unbiased
        {
            std::lock_guard<std::mutex> lock(mutex_);
            degradedUrls_.clear();
        }
    }
} // namespace net_probe
