#include "annka/flat_index.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>
#include <vector>

using annka::FlatIndex;

// One-dimensional index: for query 0 the distance of point x is x * x.
FlatIndex make_index(const std::vector<float>& points) {
    FlatIndex index(1);
    for (float point : points) {
        index.add_vector(std::vector<float>{point});
    }
    return index;
}

const std::vector<float> kZeroQuery{0};

// Dimension 0 and vectors that do not match the index must throw.
TEST(FlatIndex, RejectsWrongDimensions) {
    EXPECT_THROW(FlatIndex(0), std::invalid_argument);

    FlatIndex index(2);
    const std::vector<float> too_short{1};
    EXPECT_THROW(index.add_vector(too_short), std::invalid_argument);
    EXPECT_THROW(index.search(too_short, 1), std::invalid_argument);
}

// No results is a valid answer, not an error.
TEST(FlatIndex, ReturnsNothingForZeroKOrEmptyIndex) {
    EXPECT_TRUE(make_index({1, 2, 3}).search(kZeroQuery, 0).empty());
    EXPECT_TRUE(make_index({}).search(kZeroQuery, 5).empty());
}

// Asking for 10 of 3 vectors returns all 3.
TEST(FlatIndex, KLargerThanIndexReturnsEverything) {
    EXPECT_EQ(make_index({3, 1, 2}).search(kZeroQuery, 10).size(), 3u);
}

// Results are the k nearest vectors, sorted by distance.
TEST(FlatIndex, ReturnsNearestFirst) {
    const auto results = make_index({3, 1, 4, 2}).search(kZeroQuery, 2);
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].id, 1u);
    EXPECT_EQ(results[0].squared_distance, 1.0f);
    EXPECT_EQ(results[1].id, 3u);
    EXPECT_EQ(results[1].squared_distance, 4.0f);
}

// Equal distances are ordered by id, so results are deterministic.
TEST(FlatIndex, BreaksTiesByLowerId) {
    // All three points are at distance 1.
    const auto results = make_index({1, -1, 1}).search(kZeroQuery, 2);
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].id, 0u);
    EXPECT_EQ(results[1].id, 1u);
}

// NaN has no meaningful distance, so it is rejected in vectors and queries.
TEST(FlatIndex, RejectsNaN) {
    const std::vector<float> bad{std::numeric_limits<float>::quiet_NaN()};
    FlatIndex index(1);
    EXPECT_THROW(index.add_vector(bad), std::invalid_argument);
    EXPECT_THROW(index.search(bad, 1), std::invalid_argument);
}

// inf - inf is NaN, so infinite coordinates are rejected too.
TEST(FlatIndex, RejectsInfinity) {
    const std::vector<float> bad{std::numeric_limits<float>::infinity()};
    FlatIndex index(1);
    EXPECT_THROW(index.add_vector(bad), std::invalid_argument);
    EXPECT_THROW(index.search(bad, 1), std::invalid_argument);
}

// The bad value comes last, so copying before checking would leave data behind.
TEST(FlatIndex, RejectedVectorLeavesIndexUnchanged) {
    const std::vector<float> bad{1, std::numeric_limits<float>::quiet_NaN()};
    const std::vector<float> good{1, 2};
    FlatIndex index(2);
    EXPECT_THROW(index.add_vector(bad), std::invalid_argument);
    EXPECT_EQ(index.add_vector(good), 0u);
}
