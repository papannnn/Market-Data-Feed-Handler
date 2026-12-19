#pragma once

#include <cstdint>

#include "binance/types.hpp"

namespace binance {

    class SequenceRules {
    public:
        
        void onSnapshot(std::int64_t lastUpdateId) {
            expectedSeq = lastUpdateId + 1;
        }

        SequenceStatus onDepthUpdate(std::int64_t firstUpdateId, std::int64_t lastUpdateId) {
            if (expectedSeq > lastUpdateId) {
                return SequenceStatus::Drop;
            }

            if (expectedSeq < firstUpdateId) {
                return SequenceStatus::Gap;
            }

            expectedSeq = lastUpdateId + 1;
            return SequenceStatus::Apply;
        }

    private:
        // 0 means not yet initialized from onSnapshot
        std::int64_t expectedSeq{0};
    };

}