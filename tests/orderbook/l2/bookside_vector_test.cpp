// Including the headers here makes every test build compile them
// (header-only templates are otherwise never compiled). Add BookSide tests below.
#include <array>
#include <cstddef>
#include <expected>
#include <vector>

#include <orderbook/l2/bookside_vector.hpp>
#include <orderbook/types.hpp>

#include <gtest/gtest.h>

namespace orderbook::l2 {

    TEST(BookSideVector, HappyCaseSellSideSnapshot) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, HappyCaseBuySideSnapshot) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideInvalidEmpty) {
        BookSideVector<SellSide> bookside(7500);

        ASSERT_FALSE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestLevel.error());

        std::array<Level, 5> top5Level;
        auto result = bookside.topNLevel(top5Level);
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, result.error());
    }

    TEST(BookSideVector, BuySideInvalidEmpty) {
        BookSideVector<BuySide> bookside(7500);

        ASSERT_FALSE(bookside.isValid());
        
        auto bestLevel = bookside.bestLevel();
        ASSERT_FALSE(bestLevel.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestLevel.error());

        std::array<Level, 5> top5Level;
        auto result = bookside.topNLevel(top5Level);
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, result.error());
    }

    TEST(BookSideVector, SellSideUpdatingExistingPrice) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideUpdatingExistingPrice) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideUpdatingPriceToZero) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideUpdatingPriceToZero) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideInitSnapshotThenRecreate) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideInitSnapshotThenRecreate) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideRemoveLevel) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideRemoveLevel) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideRemoveAllLevel) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideRemoveAllLevel) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideBufferSmallerThanBook) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideBufferSmallerThanBook) {
        BookSideVector<BuySide> bookside(7500);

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

    TEST(BookSideVector, SellSideBufferLargerThanBook) {
        BookSideVector<SellSide> bookside(7500);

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

    TEST(BookSideVector, BuySideBufferLargerThanBook) {
        BookSideVector<BuySide> bookside(7500);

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
}
