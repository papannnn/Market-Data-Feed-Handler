#include <gtest/gtest.h>

#include "binance/sequence_rules.hpp"
#include "binance/types.hpp"

namespace binance {

    TEST(SequenceRulesTest, GapScenario) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(12, 20);
        ASSERT_EQ(SequenceStatus::Gap, result);
    }

    TEST(SequenceRulesTest, DropScenario) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(5, 9);
        ASSERT_EQ(SequenceStatus::Drop, result);
    }

    TEST(SequenceRulesTest, ApplyScenario) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(11, 20);
        ASSERT_EQ(SequenceStatus::Apply, result);
    }

    TEST(SequenceRulesTest, ApplyScenarioStartMiddle) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(5, 20);
        ASSERT_EQ(SequenceStatus::Apply, result);
    }

    TEST(SequenceRulesTest, ApplyScenarioMultiple) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(11, 20);
        ASSERT_EQ(SequenceStatus::Apply, result);

        result = seqRules.onDepthUpdate(21, 30);
        ASSERT_EQ(SequenceStatus::Apply, result);
    }

    TEST(SequenceRulesTest, DropScenarioLastUpdateIdOnExp) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(5, 10);
        ASSERT_EQ(SequenceStatus::Drop, result);
    }

    TEST(SequenceRulesTest, ApplyScenarioForLastUpdateId) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(8, 11);
        ASSERT_EQ(SequenceStatus::Apply, result);
    }

    TEST(SequenceRulesTest, SnapshotThenSnapshotApply) {
        SequenceRules seqRules;

        seqRules.onSnapshot(10);
        SequenceStatus result = seqRules.onDepthUpdate(20, 30);
        ASSERT_EQ(SequenceStatus::Gap, result);
        result = seqRules.onDepthUpdate(31, 35);
        ASSERT_EQ(SequenceStatus::Gap, result);

        seqRules.onSnapshot(40);
        result = seqRules.onDepthUpdate(41, 50);
        ASSERT_EQ(SequenceStatus::Apply, result);
    }

}