#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include "config/ConfigLoader.h"
#include "fetcher/IUrlListFetcher.h"
#include "parser/IUrlListParser.h"
#include "probe/IProbeStrategy.h"

namespace net_probe
{
    /**
     * Registry of named factories for fetcher, parser, and probe strategy.
     * Allows config to select implementations by name (e.g. fetcher: "default", parser: "routing-config", strategy: "ping").
     * Use getDefault() for built-in types; register* to add custom ones.
     */
    class FactoryRegistry
    {
    public:
        using FetcherFactory = std::function<std::unique_ptr<IUrlListFetcher>(const UrlListFetchConfig &)>;
        using ParserFactory = std::function<std::unique_ptr<IUrlListParser>()>;
        using StrategyFactory = std::function<std::unique_ptr<IProbeStrategy>(
            const std::string &probePath, const UrlCategoryConfig *category)>;

        static FactoryRegistry &getDefault();

        void registerFetcher(const std::string &name, FetcherFactory f);

        void registerParser(const std::string &name, ParserFactory f);

        void registerStrategy(const std::string &name, StrategyFactory f);

        std::unique_ptr<IUrlListFetcher> createFetcher(const std::string &name,
                                                       const UrlListFetchConfig &config) const;

        std::unique_ptr<IUrlListParser> createParser(const std::string &name) const;

        std::unique_ptr<IProbeStrategy> createStrategy(const std::string &name,
                                                       const std::string &probePath,
                                                       const UrlCategoryConfig *category) const;

    private:
        FactoryRegistry();

        void registerBuiltins();

        std::unordered_map<std::string, FetcherFactory> fetchers_;
        std::unordered_map<std::string, ParserFactory> parsers_;
        std::unordered_map<std::string, StrategyFactory> strategies_;
    };
} // namespace net_probe
