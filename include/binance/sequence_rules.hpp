#pragma once

#include <cstdint>

#include "binance/types.hpp"

namespace binance {

    class SequenceRules {
    public:
        
        void onSnapshot(std::int64_t lastUpdateId) {

        }

        SequenceStatus onDepthUpdate(std::int64_t firstUpdateId, std::int64_t lastUpdateId) {
            return SequenceStatus::Apply;
        }

    private:
        // 0 means not yet initialized from onSnapshot
        std::int64_t expectedSeq{0};
    };

}