#include "log/Logger.h"
#include "sdk/NetProbeSdk.h"
#include <chrono>
#include <iostream>
#include <thread>

int main(int argc, char *argv[])
{
    net_probe::Logger::init("net_probe", spdlog::level::info);

    std::string configPath = "config.example.json";
    if (argc >= 2) configPath = argv[1];

    net_probe::NetProbeSdk sdk;
    auto ec = sdk.start(configPath);
    if (ec != net_probe::ErrorCode::kOk)
    {
        std::cerr << "start failed: " << net_probe::errorCodeToString(ec) << std::endl;
        return 1;
    }

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string best = sdk.getBestUrl("live_domain", "");
    std::cout << "best url (live_domain): " << (best.empty() ? "(none)" : best) << std::endl;

    best = sdk.getBestUrl("live_domain", "");
    std::cout << "best url (live_domain, exclude a01): " << (best.empty() ? "(none)" : best) << std::endl;

    best = sdk.getBestUrl("vod_domain", "");
    std::cout << "best url (vod_domain): " << (best.empty() ? "(none)" : best) << std::endl;

    sdk.stop();
    return 0;
}
