#include "log/Logger.h"
#include <spdlog/sinks/stdout_color_sinks.h>

namespace net_probe
{
    std::shared_ptr<spdlog::logger> Logger::logger_;

    void Logger::init(const std::string &name, spdlog::level::level_enum level)
    {
        logger_ = spdlog::stdout_color_mt(name);
        logger_->set_level(level);
        logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    }
} // namespace net_probe
