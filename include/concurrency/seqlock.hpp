#pragma once

#include <atomic>
#include <cstdint>
#include <type_traits>

namespace concurrency {

    template <typename T>
    class Seqlock {
    public:
        static_assert(std::is_trivially_copyable_v<T>);

        void write([[maybe_unused]] const T& data) {

        }

        T read() const {
            return {};
        }

    private:
        std::atomic<std::uint64_t> sequenceCounter_{0};
        T data_{};
    };

}