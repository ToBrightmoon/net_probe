#include "registry/FactoryRegistry.h"
#include "fetcher/DefaultUrlListFetcher.h"
#include "parser/RoutingConfigParser.h"
#include "probe/GetProbeStrategy.h"
#include "probe/PingProbeStrategy.h"

namespace net_probe
{
    FactoryRegistry &FactoryRegistry::getDefault()
    {
        static FactoryRegistry instance;
        return instance;
    }

    FactoryRegistry::FactoryRegistry()
    {
        registerBuiltins();
    }

    void FactoryRegistry::registerBuiltins()
    {
        registerFetcher("default", [](const UrlListFetchConfig &cfg)
        {
            return std::make_unique<DefaultUrlListFetcher>(cfg);
        });

        registerParser("routing-config", []()
        {
            return std::make_unique<RoutingConfigParser>();
        });

        registerStrategy("ping", [](const std::string &probePath, const UrlCategoryConfig *)
        {
            return std::make_unique<PingProbeStrategy>(probePath);
        });

        registerStrategy("get", [](const std::string &, const UrlCategoryConfig *)
        {
            return std::make_unique<GetProbeStrategy>();
        });
    }

    void FactoryRegistry::registerFetcher(const std::string &name, FetcherFactory f)
    {
        fetchers_[name] = std::move(f);
    }

    void FactoryRegistry::registerParser(const std::string &name, ParserFactory f)
    {
        parsers_[name] = std::move(f);
    }

    void FactoryRegistry::registerStrategy(const std::string &name, StrategyFactory f)
    {
        strategies_[name] = std::move(f);
    }

    std::unique_ptr<IUrlListFetcher> FactoryRegistry::createFetcher(const std::string &name,
                                                                    const UrlListFetchConfig &config) const
    {
        auto it = fetchers_.find(name);
        if (it == fetchers_.end()) return nullptr;
        return it->second(config);
    }

    std::unique_ptr<IUrlListParser> FactoryRegistry::createParser(const std::string &name) const
    {
        auto it = parsers_.find(name);
        if (it == parsers_.end()) return nullptr;
        return it->second();
    }

    std::unique_ptr<IProbeStrategy> FactoryRegistry::createStrategy(const std::string &name,
                                                                    const std::string &probePath,
                                                                    const UrlCategoryConfig *category) const
    {
        auto it = strategies_.find(name);
        if (it == strategies_.end()) return nullptr;
        return it->second(probePath, category);
    }
} // namespace net_probe
