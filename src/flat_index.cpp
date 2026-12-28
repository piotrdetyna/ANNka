#include "annka/flat_index.hpp"
#include "annka/distance.hpp"

#include <stdexcept>
#include <span>
#include <algorithm>

namespace annka {


FlatIndex::FlatIndex(std::size_t dimension) {
    if (dimension == 0) {
        throw std::invalid_argument("Dimension must be greater than 0!");
    }
    dimension_ = dimension;
}

std::size_t FlatIndex::add_vector(std::span<const float> to_add){
    if (to_add.size() != dimension_) {
        throw std::invalid_argument("Vector dimension must match index dimension!");
    }

    data_.insert(data_.end(), to_add.begin(), to_add.end());

    std::size_t added_id = data_.size() / dimension_ - 1;
    return added_id;
}

std::vector<SearchResult> FlatIndex::search(std::span<const float> query, std::size_t k) const {
    if (query.size() != dimension_) {
        throw std::invalid_argument("Query vector dimension must match index dimension!");
    }

    std::vector<SearchResult> search_results;
    search_results.reserve(data_.size()/dimension_);

    for (std::size_t vector_id=0; vector_id<data_.size()/dimension_; vector_id++) {
        std::span<const float> vector_to_check(data_.begin() + vector_id*dimension_, dimension_);
        float squared_distance = squared_l2(query, vector_to_check);
        SearchResult search_result{vector_id, squared_distance};
        search_results.push_back(search_result);
    }
    std::sort(search_results.begin(), search_results.end(), 
        [](const SearchResult &result1, const SearchResult &result2) {
            if (result1.squared_distance != result2.squared_distance)
                return result1.squared_distance < result2.squared_distance;
            return result1.id < result2.id;
        });
    search_results.resize(std::min(k, search_results.size()));
    return search_results;
}
}