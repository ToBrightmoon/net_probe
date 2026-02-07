#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <thread>

namespace net_probe
{
    // Runs a task periodically in a background thread. RAII: stop on destroy.
    class Timer
    {
    public:
        using Callback = std::function<void()>;

        Timer() = default;

        ~Timer() { stop(); }

        Timer(const Timer &) = delete;

        Timer &operator=(const Timer &) = delete;

        // Start periodic task: every intervalMs call callback. Does nothing if already running.
        void start(int intervalMs, Callback callback);

        void stop();

        [[nodiscard]] bool isRunning() const { return running_.load(); }

    private:
        void run(int intervalMs, Callback callback);

        std::thread thread_;
        std::atomic<bool> running_{false};
    };
} // namespace net_probe
