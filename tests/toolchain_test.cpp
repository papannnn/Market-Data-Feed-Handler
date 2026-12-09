// Sanity check that the toolchain really gives us the C++23 features we chose.
// Delete once real tests exist.
#include <gtest/gtest.h>

#include <bit>
#include <cstdint>
#include <expected>

static_assert(__cplusplus >= 202302L, "C++23 required");

TEST(Toolchain, HasByteswap) {
    EXPECT_EQ(std::byteswap(std::uint32_t{0x11223344}), 0x44332211u);
}

TEST(Toolchain, HasExpected) {
    std::expected<int, int> e = std::unexpected(7);
    EXPECT_FALSE(e.has_value());
    EXPECT_EQ(e.error(), 7);
}
