#pragma once

#include <cstddef>
#include <cstring>
#include <type_traits>

namespace binance {

    template <typename T> requires std::is_trivially_copyable_v<T>
    T read(const std::byte* p) {
        T res;
        std::memcpy(&res, p, sizeof(T));
        return res;
    }

}

