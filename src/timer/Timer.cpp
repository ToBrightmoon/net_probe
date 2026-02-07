#include "timer/Timer.h"

namespace net_probe
{
    void Timer::start(int intervalMs, Callback callback)
    {
        if (running_.exchange(true)) return;
        thread_ = std::thread(&Timer::run, this, intervalMs, std::move(callback));
    }

    void Timer::stop()
    {
        if (!running_.exchange(false)) return;
        if (thread_.joinable()) thread_.join();
    }

    void Timer::run(int intervalMs, Callback callback)
    {
        while (running_.load())
        {
            callback();
            for (int remaining = intervalMs; remaining > 0 && running_.load(); remaining -= 100)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(std::min(100, remaining)));
            }
        }
    }
} // namespace net_probe
