<div align="center">
<pre>
<b>   ____    ,---.   .--.,---.   .--.</b>.--.   .--.     ____    
<b> .'  __ `. |    \  |  ||    \  |  |</b>|  | _/  /    .'  __ `. 
<b>/   '  \  \|  ,  \ |  ||  ,  \ |  |</b>| (`' ) /    /   '  \  \
<b>|___|  /  ||  |\_ \|  ||  |\_ \|  |</b>|(_ ()_)     |___|  /  |
<b>   _.-`   ||  _( )_\  ||  _( )_\  |</b>| (_,_)   __    _.-`   |
<b>.'   _    || (_ o _)  || (_ o _)  |</b>|  |\ \  |  |.'   _    |
<b>|  _( )_  ||  (_,_)\  ||  (_,_)\  |</b>|  | \ `'   /|  _( )_  |
<b>\ (_ o _) /|  |    |  ||  |    |  |</b>|  |  \    / \ (_ o _) /
<b> '.(_,_).' '--'    '--''--'    '--'</b>`--'   `'-'   '.(_,_).' 
</pre>
</div>

<h1 align="center">ANNka - Vector Search Engine</h1>
<p align="center">
  <sub><em>Named after approximate nearest neighbors (ANN) and Ania, the one closest to me.</em></sub>
</p>

ANNka is a small vector search engine written from scratch in C++20. Given a query vector, it returns the `k` closest stored vectors by Euclidean distance.

**Status:** work in progress. Exact (brute-force) search works and is tested. Approximate search with HNSW is planned and will be measured against the exact results.

## Example

```cpp
#include "annka/flat_index.hpp"

#include <iostream>

int main() {
    annka::FlatIndex index(2);    // 2-dimensional vectors
    index.add_vector({{1, 2}});   // id 0
    index.add_vector({{5, 5}});   // id 1
    index.add_vector({{0, 3}});   // id 2

    for (const auto& result : index.search({{1, 2}}, 2)) {
        std::cout << result.id << ' ' << result.squared_distance << '\n';
    }
}
```

Output, as `id squared_distance`, nearest first:

```
0 0
2 2
```

## Build

Requires CMake 3.24+ and a C++20 compiler. Tested with GCC 15.2 on Ubuntu (WSL).

```sh
cmake -S . -B build
cmake --build build
./build/demo
ctest --test-dir build --output-on-failure
```

The default build type is `Release`. The first configure downloads GoogleTest; to skip the tests and the download, pass `-DANNKA_BUILD_TESTS=OFF`.

To use ANNka from another CMake project, add it as a subdirectory:

```cmake
add_subdirectory(annka)
target_link_libraries(your_app PRIVATE annka)
```

## API

| Function | Description |
| --- | --- |
| `FlatIndex(dimension)` | Creates an empty index. The dimension must be greater than 0. |
| `add_vector(v)` | Copies `v` into the index and returns its id. Ids are consecutive, starting at 0. |
| `search(query, k)` | Returns up to `k` nearest vectors as `{id, squared_distance}`, nearest first. |
| `squared_l2(a, b)` | Squared Euclidean distance between two vectors of equal length. |

Mismatched dimensions, and vectors or queries containing NaN or infinity, throw `std::invalid_argument`. An empty index or `k = 0` gives an empty result.

## How it works

`FlatIndex` compares the query with every stored vector, so its results are exact. For `n` vectors of dimension `d`, a search takes `O(n·d + n·log k)` time in the worst case and `O(k)` extra memory.

- **Contiguous storage.** All vectors sit one after another in a single `std::vector<float>`. A search reads memory sequentially, and a vector's id is its position.
- **Bounded max-heap.** The heap holds the best `k` results so far, with the worst on top. Most candidates can be rejected with one comparison, without sorting all `n` distances.
- **Squared distance.** The square root does not change the ordering, so it is skipped.
- **Deterministic ties.** Equal distances are ordered by lower id.
- **Finite values only.** NaN breaks the ordering the heap relies on, and `inf - inf` is NaN, so both are rejected on input.

## Limitations

- Vectors cannot be removed or updated, and the index cannot be saved to disk.
- Distances are 32-bit floats. Coordinate differences above about `1.8e19` overflow to infinity when squared, and the ordering of such results is lost.

## Roadmap

- [x] Exact search (`FlatIndex`)
- [x] Unit tests
- [ ] AVX2 distance computation
- [ ] HNSW index
- [ ] Parallel index construction
- [ ] Benchmarks: recall and queries per second against `FlatIndex`

## Project layout

```
include/annka/   public headers
src/             implementation
tests/           GoogleTest unit tests
main.cpp         demo
```
