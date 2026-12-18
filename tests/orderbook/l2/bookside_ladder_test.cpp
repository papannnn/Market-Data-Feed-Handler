// Including the headers here makes every test build compile them
// (header-only templates are otherwise never compiled). Add BookSide tests below.
#include <array>
#include <cstddef>
#include <expected>
#include <vector>

#include <orderbook/l2/bookside_ladder.hpp>
#include <orderbook/types.hpp>

#include <gtest/gtest.h>

namespace orderbook::l2 {

    TEST(BookSideLadder, HappyCaseSellSideSnapshot) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(1, bestLevel->first);
        ASSERT_EQ(1, bestLevel->second);

        std::array<Level, 5> top5Level;
        std::size_t n = bookside.topNLevel(top5Level).value();
        
        std::vector<Level> expectedLevel = {
            {1, 1},
            {2, 1},
            {3, 1},
            {4, 1},
            {5, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, HappyCaseBuySideSnapshot) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(5, bestLevel->first);
        ASSERT_EQ(1, bestLevel->second);

        std::array<Level, 5> top5Level;
        std::size_t n = bookside.topNLevel(top5Level).value();
        
        std::vector<Level> expectedLevel = {
            {5, 1},
            {4, 1},
            {3, 1},
            {2, 1},
            {1, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideInvalidEmpty) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        ASSERT_FALSE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestLevel.error());

        std::array<Level, 5> top5Level;
        auto result = bookside.topNLevel(top5Level);
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, result.error());
    }

    TEST(BookSideLadder, BuySideInvalidEmpty) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        ASSERT_FALSE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestLevel.error());

        std::array<Level, 5> top5Level;
        auto result = bookside.topNLevel(top5Level);
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, result.error());
    }

    TEST(BookSideLadder, SellSideUpdatingExistingPrice) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.set({ 3, 5 });
        bookside.set({ 2, 5 });
        bookside.set({ 1, 5 });
        bookside.set({ 5, 5 });
        bookside.set({ 4, 5 });

        ASSERT_TRUE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(1, bestLevel->first);
        ASSERT_EQ(5, bestLevel->second);

        std::array<Level, 10> top5Level;
        std::size_t n = bookside.topNLevel(top5Level).value();
        
        std::vector<Level> expectedLevel = {
            {1, 5},
            {2, 5},
            {3, 5},
            {4, 5},
            {5, 5}
        };

        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideUpdatingExistingPrice) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.set({ 3, 5 });
        bookside.set({ 2, 5 });
        bookside.set({ 1, 5 });
        bookside.set({ 5, 5 });
        bookside.set({ 4, 5 });

        ASSERT_TRUE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(5, bestLevel->first);
        ASSERT_EQ(5, bestLevel->second);

        std::array<Level, 10> top5Level;
        std::size_t n = bookside.topNLevel(top5Level).value();
        
        std::vector<Level> expectedLevel = {
            {5, 5},
            {4, 5},
            {3, 5},
            {2, 5},
            {1, 5}
        };

        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideUpdatingPriceToZero) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.set({ 3, 0 });
        bookside.set({ 2, 0 });
        bookside.set({ 1, 0 });
        bookside.set({ 9, 0 }); // Unknown Price
        bookside.set({ 5, 5 });
        bookside.set({ 4, 5 });

        ASSERT_TRUE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(4, bestLevel->first);
        ASSERT_EQ(5, bestLevel->second);

        std::array<Level, 5> top5Level;
        std::size_t n = bookside.topNLevel(top5Level).value();
        
        std::vector<Level> expectedLevel = {
            {4, 5},
            {5, 5}
        };

        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideUpdatingPriceToZero) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.set({ 3, 0 });
        bookside.set({ 2, 5 });
        bookside.set({ 1, 5 });
        bookside.set({ 5, 0 });
        bookside.set({ 4, 0 });

        ASSERT_TRUE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(2, bestLevel->first);
        ASSERT_EQ(5, bestLevel->second);

        std::array<Level, 5> top5Level;
        std::size_t n = bookside.topNLevel(top5Level).value();
        
        std::vector<Level> expectedLevel = {
            {2, 5},
            {1, 5}
        };

        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideInitSnapshotThenRecreate) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());

        bookside.reset();
        ASSERT_FALSE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestLevel.error());

        std::array<Level, 10> top5Level;
        auto result = bookside.topNLevel(top5Level);
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, result.error());

        bookside.set({ 9, 1 });
        bookside.set({ 6, 1 });
        bookside.set({ 7, 1 });
        bookside.set({ 10, 1 });
        bookside.set({ 8, 1 });
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());

        bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(6, bestLevel->first);
        ASSERT_EQ(1, bestLevel->second);

        std::size_t n = bookside.topNLevel(top5Level).value();
        std::vector<Level> expectedLevel = {
            {6, 1},
            {7, 1},
            {8, 1},
            {9, 1},
            {10, 1}
        };
        
        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideInitSnapshotThenRecreate) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());

        bookside.reset();
        ASSERT_FALSE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestLevel.error());

        std::array<Level, 10> top5Level;
        auto result = bookside.topNLevel(top5Level);
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, result.error());

        bookside.set({ 9, 1 });
        bookside.set({ 6, 1 });
        bookside.set({ 7, 1 });
        bookside.set({ 10, 1 });
        bookside.set({ 8, 1 });
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());

        bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(10, bestLevel->first);
        ASSERT_EQ(1, bestLevel->second);

        std::size_t n = bookside.topNLevel(top5Level).value();
        std::vector<Level> expectedLevel = {
            {10, 1},
            {9, 1},
            {8, 1},
            {7, 1},
            {6, 1}
        };
        
        ASSERT_EQ(expectedLevel.size(), n);
        
        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top5Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top5Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideRemoveLevel) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.remove(1); // Best
        bookside.remove(3); // Middle
        bookside.remove(5); // Worst
        bookside.remove(9); // Unknown Price

        ASSERT_TRUE(bookside.isValid());

        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(2, bestLevel->first);
        ASSERT_EQ(1, bestLevel->second);

        std::array<Level, 10> top10Level;
        std::size_t n = bookside.topNLevel(top10Level).value();

        std::vector<Level> expectedLevel = {
            {2, 1},
            {4, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top10Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top10Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideRemoveLevel) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.remove(5); // Best
        bookside.remove(3); // Middle
        bookside.remove(1); // Worst
        bookside.remove(9); // Unknown Price

        ASSERT_TRUE(bookside.isValid());

        auto bestLevel = bookside.bestLevel();
        ASSERT_TRUE(bestLevel.has_value());
        ASSERT_EQ(4, bestLevel->first);
        ASSERT_EQ(1, bestLevel->second);

        std::array<Level, 10> top10Level;
        std::size_t n = bookside.topNLevel(top10Level).value();

        std::vector<Level> expectedLevel = {
            {4, 1},
            {2, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top10Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top10Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideRemoveAllLevel) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.remove(1);
        bookside.remove(2);
        bookside.remove(3);
        bookside.remove(4);
        bookside.remove(5);

        ASSERT_TRUE(bookside.isValid()); // Empty side is still a valid side

        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookEmpty, bestLevel.error());

        std::array<Level, 10> top10Level;
        std::size_t n = bookside.topNLevel(top10Level).value();

        std::vector<Level> expectedLevel = {};

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top10Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top10Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideRemoveAllLevel) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        bookside.remove(1);
        bookside.remove(2);
        bookside.remove(3);
        bookside.remove(4);
        bookside.remove(5);

        ASSERT_TRUE(bookside.isValid()); // Empty side is still a valid side

        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookEmpty, bestLevel.error());

        std::array<Level, 10> top10Level;
        std::size_t n = bookside.topNLevel(top10Level).value();

        std::vector<Level> expectedLevel = {};

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top10Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top10Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideBufferSmallerThanBook) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        std::array<Level, 3> top3Level;
        std::size_t n = bookside.topNLevel(top3Level).value();

        std::vector<Level> expectedLevel = {
            {1, 1},
            {2, 1},
            {3, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top3Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top3Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideBufferSmallerThanBook) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        std::array<Level, 3> top3Level;
        std::size_t n = bookside.topNLevel(top3Level).value();

        std::vector<Level> expectedLevel = {
            {5, 1},
            {4, 1},
            {3, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top3Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top3Level[i].second);
        }
    }

    TEST(BookSideLadder, SellSideBufferLargerThanBook) {
        BookSideLadder<SellSide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        std::array<Level, 8> top8Level;
        top8Level.fill({ -1, -1 });
        std::size_t n = bookside.topNLevel(top8Level).value();

        std::vector<Level> expectedLevel = {
            {1, 1},
            {2, 1},
            {3, 1},
            {4, 1},
            {5, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top8Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top8Level[i].second);
        }

        for (std::size_t i = n; i < top8Level.size(); ++i) { // Untouched
            ASSERT_EQ(-1, top8Level[i].first);
            ASSERT_EQ(-1, top8Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideBufferLargerThanBook) {
        BookSideLadder<BuySide, 16> bookside(0, 1);

        bookside.set({ 3, 1 });
        bookside.set({ 2, 1 });
        bookside.set({ 1, 1 });
        bookside.set({ 5, 1 });
        bookside.set({ 4, 1 });
        bookside.onSnapshotEvent();

        std::array<Level, 8> top8Level;
        top8Level.fill({ -1, -1 });
        std::size_t n = bookside.topNLevel(top8Level).value();

        std::vector<Level> expectedLevel = {
            {5, 1},
            {4, 1},
            {3, 1},
            {2, 1},
            {1, 1}
        };

        ASSERT_EQ(expectedLevel.size(), n);

        for (std::size_t i = 0; i < expectedLevel.size(); ++i) {
            ASSERT_EQ(expectedLevel[i].first, top8Level[i].first);
            ASSERT_EQ(expectedLevel[i].second, top8Level[i].second);
        }

        for (std::size_t i = n; i < top8Level.size(); ++i) { // Untouched
            ASSERT_EQ(-1, top8Level[i].first);
            ASSERT_EQ(-1, top8Level[i].second);
        }
    }

    TEST(BookSideLadder, BuySideRejectBelowBase) {
        BookSideLadder<BuySide, 16> bookside(10, 1);

        bookside.set({9, 1}); // Below base
        bookside.set({10, 1});
        bookside.set({25, 1});
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());
        ASSERT_EQ(2u, bookside.size());

        auto bestPrice = bookside.bestLevel();
        ASSERT_TRUE(bestPrice.has_value());
        ASSERT_EQ(25, bestPrice->first);
        ASSERT_EQ(1, bestPrice->second);

        std::array<Level, 16> actual;
        auto n = bookside.topNLevel(actual);
        ASSERT_TRUE(n.has_value());

        std::vector<Level> expected{
            {25, 1},
            {10, 1}
        };
    
        ASSERT_EQ(expected.size(), *n);

        for (std::size_t i = 0; i < expected.size(); ++i) {
            ASSERT_EQ(expected[i].first, actual[i].first);
            ASSERT_EQ(expected[i].second, actual[i].second);
        }
    }

    TEST(BookSideLadder, SellSideRejectBelowBase) {
        BookSideLadder<SellSide, 16> bookside(10, 1);

        bookside.set({9, 1}); // Below base
        bookside.set({10, 1});
        bookside.set({25, 1});
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());
        ASSERT_EQ(2u, bookside.size());

        auto bestPrice = bookside.bestLevel();
        ASSERT_TRUE(bestPrice.has_value());
        ASSERT_EQ(10, bestPrice->first);
        ASSERT_EQ(1, bestPrice->second);

        std::array<Level, 16> actual;
        auto n = bookside.topNLevel(actual);
        ASSERT_TRUE(n.has_value());

        std::vector<Level> expected{
            {10, 1},
            {25, 1}
        };
    
        ASSERT_EQ(expected.size(), *n);

        for (std::size_t i = 0; i < expected.size(); ++i) {
            ASSERT_EQ(expected[i].first, actual[i].first);
            ASSERT_EQ(expected[i].second, actual[i].second);
        }
    }

    TEST(BookSideLadder, BuySideRejectOverLimit) {
        BookSideLadder<BuySide, 16> bookside(10, 1);

        bookside.set({26, 1}); // Over limit
        bookside.set({10, 1});
        bookside.set({25, 1});
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());
        ASSERT_EQ(2u, bookside.size());

        auto bestPrice = bookside.bestLevel();
        ASSERT_TRUE(bestPrice.has_value());
        ASSERT_EQ(25, bestPrice->first);
        ASSERT_EQ(1, bestPrice->second);

        std::array<Level, 16> actual;
        auto n = bookside.topNLevel(actual);
        ASSERT_TRUE(n.has_value());

        std::vector<Level> expected{
            {25, 1},
            {10, 1}
        };
    
        ASSERT_EQ(expected.size(), *n);

        for (std::size_t i = 0; i < expected.size(); ++i) {
            ASSERT_EQ(expected[i].first, actual[i].first);
            ASSERT_EQ(expected[i].second, actual[i].second);
        }
    }

    TEST(BookSideLadder, SellSideRejectOverLimit) {
        BookSideLadder<SellSide, 16> bookside(10, 1);

        bookside.set({26, 1}); // Over limit
        bookside.set({10, 1});
        bookside.set({25, 1});
        bookside.onSnapshotEvent();

        ASSERT_TRUE(bookside.isValid());
        ASSERT_EQ(2u, bookside.size());

        auto bestPrice = bookside.bestLevel();
        ASSERT_TRUE(bestPrice.has_value());
        ASSERT_EQ(10, bestPrice->first);
        ASSERT_EQ(1, bestPrice->second);

        std::array<Level, 16> actual;
        auto n = bookside.topNLevel(actual);
        ASSERT_TRUE(n.has_value());

        std::vector<Level> expected{
            {10, 1},
            {25, 1}
        };
    
        ASSERT_EQ(expected.size(), *n);

        for (std::size_t i = 0; i < expected.size(); ++i) {
            ASSERT_EQ(expected[i].first, actual[i].first);
            ASSERT_EQ(expected[i].second, actual[i].second);
        }
    }
}
