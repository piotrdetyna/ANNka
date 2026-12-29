#include "annka/flat_index.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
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

// {id, squared distance}: pairs can be compared and printed by GoogleTest.
using Match = std::pair<std::size_t, float>;

std::vector<Match> to_matches(const std::vector<annka::SearchResult>& results) {
    std::vector<Match> matches;
    for (const auto& result : results) {
        matches.emplace_back(result.id, result.squared_distance);
    }
    return matches;
}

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

// With dimension 1 and query 0, a wrong offset between vectors or an ignored
// query would go unnoticed. Here both change the distances.
TEST(FlatIndex, SearchesMultidimensionalVectorsWithNonZeroQuery) {
    FlatIndex index(2);
    index.add_vector(std::vector<float>{1, 5});
    index.add_vector(std::vector<float>{4, 1});
    index.add_vector(std::vector<float>{6, 6});
    index.add_vector(std::vector<float>{5, 3});

    const std::vector<float> query{4, 2};
    const std::vector<Match> expected{{1, 1}, {3, 2}, {0, 18}, {2, 20}};
    EXPECT_EQ(to_matches(index.search(query, 4)), expected);
}

// Ids alone do not prove that nothing was left behind: one stray float shifts
// the stored vectors but not the next id. Searching checks the contents too.
TEST(FlatIndex, RejectedVectorLeavesIndexUnchanged) {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    // Bad values come last, so copying before checking would leave data behind.
    const std::vector<std::vector<float>> rejected{
        {7, nan}, {7, inf}, {7}, {7, 8, 9}};
    const std::vector<float> first{1, 2};
    const std::vector<float> second{3, 4};
    const std::vector<Match> expected{{0, 0}, {1, 8}};

    for (std::size_t i = 0; i < rejected.size(); ++i) {
        for (const bool start_empty : {true, false}) {
            SCOPED_TRACE(testing::Message() << "rejected[" << i << "]"
                                            << " start_empty=" << start_empty);
            FlatIndex index(2);
            if (!start_empty) {
                EXPECT_EQ(index.add_vector(first), 0u);
            }
            EXPECT_THROW(index.add_vector(rejected[i]), std::invalid_argument);
            if (start_empty) {
                EXPECT_EQ(index.add_vector(first), 0u);
            }
            EXPECT_EQ(index.add_vector(second), 1u);
            EXPECT_EQ(to_matches(index.search(first, 10)), expected);
        }
    }
}

// Compares search with a simple reference: compute every distance, sort all of
// them, keep k. It shares no code with the library, so it cannot share its bugs.
// Coordinates are small integers: floats represent all distances exactly, in any
// order of summation, and ties are common.
TEST(FlatIndex, MatchesReferenceOnRandomData) {
    constexpr std::uint32_t kSeed = 12345;
    std::mt19937 rng(kSeed);
    // rng() % 7 instead of uniform_int_distribution, whose output differs
    // between standard libraries. The slight bias does not matter here.
    const auto random_vector = [&rng](std::size_t dimension) {
        std::vector<float> v(dimension);
        for (float& x : v) {
            x = static_cast<float>(static_cast<int>(rng() % 7) - 3);
        }
        return v;
    };

    for (const std::size_t dimension : {1, 2, 3, 8, 17}) {
        for (const std::size_t count : {0, 1, 10, 100}) {
            FlatIndex index(dimension);
            std::vector<std::vector<float>> vectors;
            for (std::size_t id = 0; id < count; ++id) {
                vectors.push_back(random_vector(dimension));
                ASSERT_EQ(index.add_vector(vectors.back()), id);
            }

            for (int repeat = 0; repeat < 5; ++repeat) {
                const std::vector<float> query = random_vector(dimension);
                std::vector<std::pair<int, std::size_t>> reference;
                for (std::size_t id = 0; id < count; ++id) {
                    int distance = 0;
                    for (std::size_t i = 0; i < dimension; ++i) {
                        const int difference = static_cast<int>(query[i]) -
                                               static_cast<int>(vectors[id][i]);
                        distance += difference * difference;
                    }
                    reference.emplace_back(distance, id);
                }
                // Pairs compare by distance first, then by id.
                std::sort(reference.begin(), reference.end());

                for (const std::size_t k :
                     {std::size_t{0}, std::size_t{1}, std::size_t{5}, count, count + 3}) {
                    SCOPED_TRACE(testing::Message()
                                 << "seed=" << kSeed << " dimension=" << dimension
                                 << " count=" << count << " repeat=" << repeat
                                 << " k=" << k);
                    std::vector<Match> expected;
                    for (std::size_t i = 0; i < std::min(k, count); ++i) {
                        expected.emplace_back(reference[i].second,
                                              static_cast<float>(reference[i].first));
                    }
                    ASSERT_EQ(to_matches(index.search(query, k)), expected);
                }
            }
        }
    }
}
