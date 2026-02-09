#include "storage/hnsw_index.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
    // Create an index with dimension 3
    vdb::HnswParams params;
    params.M = 8;
    params.ef_construction = 100;
    params.ef_search = 50;

    vdb::HnswIndex index(3, vdb::MetricType::L2, params);

    // Insert some vectors
    std::vector<std::vector<float>> vectors = {
        {1.0f, 0.0f, 0.0f},   // id 1
        {0.0f, 1.0f, 0.0f},   // id 2
        {0.0f, 0.0f, 1.0f},   // id 3
        {1.0f, 1.0f, 0.0f},   // id 4
        {1.0f, 1.0f, 1.0f},   // id 5
        {0.5f, 0.5f, 0.5f},   // id 6
        {0.1f, 0.2f, 0.3f},   // id 7
        {2.0f, 0.0f, 0.0f},   // id 8
        {0.0f, 2.0f, 0.0f},   // id 9
        {0.0f, 0.0f, 2.0f},   // id 10
    };

    for (size_t i = 0; i < vectors.size(); ++i) {
        index.insert(static_cast<vdb::VectorId>(i + 1), vectors[i].data());
    }

    assert(index.size() == 10);

    // Search for nearest neighbor to [1.0, 0.0, 0.0]
    std::vector<float> query = {1.0f, 0.0f, 0.0f};
    auto results = index.search(query.data(), 3);

    assert(!results.empty());
    // The closest should be id 1 (exact match, distance 0)
    assert(results[0].id == 1);
    assert(results[0].distance < 0.001f);

    std::cout << "Search results for [1.0, 0.0, 0.0]:" << std::endl;
    for (const auto& r : results) {
        std::cout << "  id=" << r.id << " dist=" << r.distance << std::endl;
    }

    // Search for nearest neighbor to [0.5, 0.5, 0.5]
    query = {0.5f, 0.5f, 0.5f};
    results = index.search(query.data(), 3);

    assert(!results.empty());
    assert(results[0].id == 6); // exact match
    assert(results[0].distance < 0.001f);

    std::cout << "Search results for [0.5, 0.5, 0.5]:" << std::endl;
    for (const auto& r : results) {
        std::cout << "  id=" << r.id << " dist=" << r.distance << std::endl;
    }

    // Test deletion
    index.mark_deleted(6);
    results = index.search(query.data(), 1);
    // After deleting id 6, the closest should not be id 6
    if (!results.empty()) {
        assert(results[0].id != 6);
    }

    // Test memory usage
    size_t mem = index.memory_usage();
    assert(mem > 0);
    std::cout << "Index memory usage: " << mem << " bytes" << std::endl;

    std::cout << "All HNSW tests passed!" << std::endl;
    return 0;
}
