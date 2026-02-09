#pragma once

#include "core/types.h"
#include "storage/distance.h"
#include "storage/hnsw_node.h"
#include <mutex>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vdb {

struct HnswParams {
    uint32_t M = 16;
    uint32_t ef_construction = 200;
    uint32_t ef_search = 50;
};

class HnswIndex {
public:
    HnswIndex(Dimension dim, MetricType metric, HnswParams params = {});

    void insert(VectorId id, const float* data);
    std::vector<SearchResult> search(const float* query, uint32_t k) const;
    void mark_deleted(VectorId id);
    size_t memory_usage() const;
    size_t size() const;

private:
    int random_level();

    std::vector<std::pair<float, VectorId>> search_layer(
        const float* query, VectorId entry, int level, uint32_t ef) const;

    std::vector<VectorId> select_neighbors(
        const float* query,
        std::vector<std::pair<float, VectorId>>& candidates,
        uint32_t max_neighbors) const;

    const float* get_vector(VectorId id) const;

    DistanceFunc dist_func_;
    Dimension dimension_;
    HnswParams params_;

    std::unordered_map<VectorId, HnswNode> nodes_;
    std::unordered_map<VectorId, std::vector<float>> vectors_;
    std::unordered_set<VectorId> deleted_;

    int max_level_ = -1;
    VectorId entry_point_ = 0;
    bool has_entry_ = false;

    mutable std::mutex mutex_;
    mutable std::mt19937 rng_{42};
    double level_mult_;
};

} // namespace vdb
