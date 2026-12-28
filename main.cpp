#include "annka/flat_index.hpp"

#include <iostream>

int main() {
    annka::FlatIndex index(2);
    index.add_vector({{1, 2}});
    index.add_vector({{5, 5}});
    index.add_vector({{0, 3}});

    std::vector<annka::SearchResult> search_results = index.search({{1, 2}}, 2);
    for (annka::SearchResult result : search_results) {
        std::cout << result.id << ' ' << result.squared_distance << '\n';
    }

    return 0;
}