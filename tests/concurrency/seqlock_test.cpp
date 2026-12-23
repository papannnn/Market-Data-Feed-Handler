#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <thread>

#include "concurrency/seqlock.hpp"

namespace concurrency {

    namespace {
        struct TestFrame {
            std::array<std::uint64_t, 16> values{};

            bool operator==(const TestFrame&) const = default;
        };
    }

    TEST(SeqlockTest, ReadBeforeAnyWrite) {
        Seqlock<TestFrame> seqlock;

        auto res = seqlock.read();
        std::array<std::uint64_t, 16> expectedArr{};
        TestFrame expected{
            expectedArr
        };

        ASSERT_EQ(expected, res);
    }

    TEST(SeqlockTest, WriteThenRead) {
        Seqlock<TestFrame> seqlock;

        std::array<std::uint64_t, 16> expectedArr{};
        for (std::size_t i = 0; i < 16; ++i) {
            expectedArr[i] = i;
        }
        TestFrame expected{
            expectedArr
        };

        seqlock.write(expected);

        auto res = seqlock.read();
        ASSERT_EQ(expected, res);
    }

    TEST(SeqlockTest, TwoWritesThenRead) {
        Seqlock<TestFrame> seqlock;

        std::array<std::uint64_t, 16> expectedArr{};
        for (std::size_t i = 0; i < 16; ++i) {
            expectedArr[i] = i;
        }

        TestFrame write1{
            expectedArr
        };

        seqlock.write(write1);

        for (std::size_t i = 0; i < 16; ++i) {
            expectedArr[i] = i * 2;
        }

        TestFrame write2{
            expectedArr
        };
        seqlock.write(write2);

        auto res = seqlock.read();
        ASSERT_EQ(write2, res);
    }

    TEST(SeqlockTest, ConcurrentWriteRead) {
        Seqlock<TestFrame> seqlock;
        std::atomic<bool> done{false};

        std::jthread writer([&] () {
            for (std::size_t i = 1; i <= 100'000; ++i) {
                TestFrame frame;
                frame.values.fill(i);
                seqlock.write(frame);
            }

            done = true;
        });

        std::size_t tornRead = 0;
        while (!done) {
            TestFrame frame = seqlock.read();
            for (auto val : frame.values) {
                if (val != frame.values[0]) {
                    ++tornRead;
                    break;
                }
            }
        }

        ASSERT_EQ(0u, tornRead);

        TestFrame expected;
        expected.values.fill(100'000);
        ASSERT_EQ(expected, seqlock.read());
    }

}
