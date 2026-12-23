#pragma once

#include <atomic>
#include <cstdint>
#include <stdatomic.h>
#include <type_traits>

namespace concurrency {

    template <typename T>
    class Seqlock {
    public:
        static_assert(std::is_trivially_copyable_v<T>);

        // Expected to data race
        [[gnu::no_sanitize("thread")]] void write(const T& data) {
            std::uint64_t seq = sequenceCounter_.load(std::memory_order::relaxed);
            sequenceCounter_.store(seq + 1, std::memory_order_relaxed);

            std::atomic_thread_fence(std::memory_order_release);

            data_ = data;

            sequenceCounter_.store(seq + 2, std::memory_order_release);
        }

        // Expected to data race
        [[gnu::no_sanitize("thread")]] T read() const {
            while (true) {
                std::uint64_t before = sequenceCounter_.load(std::memory_order_acquire);
                if (before % 2 == 1) {
                    continue;
                }

                T val = data_;
                
                std::atomic_thread_fence(std::memory_order_acquire);
                std::uint64_t after = sequenceCounter_.load(std::memory_order_relaxed);
                if (before == after) {
                    return val;
                }
            }
        }

    private:
        std::atomic<std::uint64_t> sequenceCounter_{0};
        T data_{};
    };

}