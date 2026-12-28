#pragma once

#include <cstddef>
#include <vector>
#include <span>

namespace annka {
struct SearchResult {
    std::size_t id;
    float squared_distance;
};

class FlatIndex {
    public:
        explicit FlatIndex(std::size_t dimension);
        std::size_t add_vector(std::span<const float> v);
        std::vector<SearchResult> search(std::span<const float> query, std::size_t k) const;
    private:
        std::vector<float> data_;
        std::size_t dimension_;

};

}