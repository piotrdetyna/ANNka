#include "annka/flat_index.hpp"
#include "annka/distance.hpp"

#include <stdexcept>
#include <span>
#include <algorithm>
#include <cmath>

namespace annka {

namespace {
bool are_finite(std::span<const float> v) {
    for (const float a : v) {
        if (!std::isfinite(a)) {
            return false;
        }
    }
    return true;
}
} // namespace

FlatIndex::FlatIndex(std::size_t dimension) : dimension_(dimension) {
    if (dimension == 0) {
        throw std::invalid_argument("Dimension must be greater than 0!");
    }
}

std::size_t FlatIndex::add_vector(std::span<const float> to_add){
    if (to_add.size() != dimension_) {
        throw std::invalid_argument("Vector dimension must match index dimension!");
    }

    if (!are_finite(to_add)) {
        throw std::invalid_argument("Vector must not contain NaN or inf values!");
    }

    data_.insert(data_.end(), to_add.begin(), to_add.end());

    std::size_t added_id = data_.size() / dimension_ - 1;
    return added_id;
}

std::vector<SearchResult> FlatIndex::search(std::span<const float> query, std::size_t k) const {
    if (query.size() != dimension_) {
        throw std::invalid_argument("Query vector dimension must match index dimension!");
    }
    if (!are_finite(query)) {
        throw std::invalid_argument("Query vector must not contain NaN or inf values!");
    }

    std::size_t vector_count = data_.size()/dimension_;
    std::vector<SearchResult> search_results;
    k = std::min(vector_count, k);
    search_results.reserve(k+1);

    if (k == 0) {
        return search_results;
    }

    for (std::size_t vector_id=0; vector_id<vector_count; vector_id++) {
        std::span<const float> vector_to_check(data_.begin() + vector_id*dimension_, dimension_);
        float squared_distance = squared_l2(query, vector_to_check);
        SearchResult search_result{vector_id, squared_distance};

        if (search_results.size() == k && search_results.front() < search_result){
            continue;
        }

        search_results.push_back(search_result);
        std::push_heap(search_results.begin(), search_results.end());

        if (search_results.size() > k) {
            std::pop_heap(search_results.begin(), search_results.end());
            search_results.pop_back();
        }

    }
    std::sort_heap(search_results.begin(), search_results.end());
    return search_results;
}
}