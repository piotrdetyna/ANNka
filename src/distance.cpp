#include "annka/distance.hpp"

#include <stdexcept>
#include <cstddef>

namespace annka {

float squared_l2(std::span<const float> a, std::span<const float> b) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("Vectors must be the same length!");
    }

    float distance = 0;
    for (std::size_t i=0; i<a.size(); i++) {
        distance += (a[i]-b[i]) * (a[i]-b[i]);
    }
    return distance;
}
}  
