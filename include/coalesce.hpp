#pragma once

#include <atomic>









class Coalescer {
public:
    template <typename Job>
    void request(Job&& job) {
        requested.store(true, std::memory_order_release);

        while (requested.load(std::memory_order_acquire)) {
            if (busy.test_and_set(std::memory_order_acquire)) {
                return;
            }

            struct Release {
                std::atomic_flag& flag;
                ~Release() { flag.clear(std::memory_order_release); }
            } release{busy};

            requested.store(false, std::memory_order_release);
            job();
        }
    }

private:
    std::atomic<bool> requested{false};
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
};
