#include "annka/distance.hpp"
#include "annka/flat_index.hpp"

#include <iostream>

using namespace std;

int main() {
    annka::FlatIndex index(2);
    index.add_vector({{1, 2}});
    index.add_vector({{5, 5}});
    index.add_vector({{0, 3}});

    std::vector<annka::SearchResult> search_results = index.search({{1, 2}}, 2);
    for (annka::SearchResult result : search_results) {
        cout << result.id << ' ' << result.squared_distance << '\n';
    }

    return 0;
}