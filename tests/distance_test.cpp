#include "annka/distance.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

using annka::squared_l2;

// 3^2 + 4^2 = 25: the result is squared, without a square root.
TEST(SquaredL2, ReturnsSquaredDistance) {
    const std::vector<float> a{0, 0};
    const std::vector<float> b{3, 4};
    EXPECT_EQ(squared_l2(a, b), 25.0f);
}

// Checked both ways: either argument may be the shorter one.
TEST(SquaredL2, ThrowsOnDifferentLengths) {
    const std::vector<float> shorter{1, 2};
    const std::vector<float> longer{1, 2, 3};
    EXPECT_THROW(squared_l2(shorter, longer), std::invalid_argument);
    EXPECT_THROW(squared_l2(longer, shorter), std::invalid_argument);
}

// Only one coordinate differs, so skipping it gives 0 instead of 9.
// Lengths 1-20 cover full blocks of 8 and leftovers of a future AVX2 version.
TEST(SquaredL2, CountsEveryCoordinateOnce) {
    for (std::size_t length = 1; length <= 20; ++length) {
        const std::vector<float> zeros(length, 0.0f);
        for (std::size_t position = 0; position < length; ++position) {
            std::vector<float> v(length, 0.0f);
            v[position] = 3.0f;
            EXPECT_EQ(squared_l2(zeros, v), 9.0f)
                << "length=" << length << " position=" << position;
        }
    }
}
