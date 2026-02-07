#pragma once

#include <memory>
#include <spdlog/spdlog.h>

namespace net_probe
{
    class Logger
    {
    public:
        static void init(const std::string &name = "net_probe", spdlog::level::level_enum level = spdlog::level::info);

        static std::shared_ptr<spdlog::logger> get() { return logger_; }

    private:
        static std::shared_ptr<spdlog::logger> logger_;
    };

#define NET_PROBE_LOG_TRACE(...)    ::net_probe::Logger::get()->trace(__VA_ARGS__)
#define NET_PROBE_LOG_DEBUG(...)    ::net_probe::Logger::get()->debug(__VA_ARGS__)
#define NET_PROBE_LOG_INFO(...)     ::net_probe::Logger::get()->info(__VA_ARGS__)
#define NET_PROBE_LOG_WARN(...)     ::net_probe::Logger::get()->warn(__VA_ARGS__)
#define NET_PROBE_LOG_ERROR(...)    ::net_probe::Logger::get()->error(__VA_ARGS__)
} // namespace net_probe
