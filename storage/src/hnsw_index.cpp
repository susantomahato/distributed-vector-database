#include "storage/hnsw_index.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <unordered_set>

namespace vdb {

HnswIndex::HnswIndex(Dimension dim, MetricType metric, HnswParams params)
    : dist_func_(get_distance_func(metric))
    , dimension_(dim)
    , params_(params)
    , level_mult_(1.0 / std::log(static_cast<double>(params.M))) {}

int HnswIndex::random_level() {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    double r = dist(rng_);
    return static_cast<int>(-std::log(r) * level_mult_);
}

const float* HnswIndex::get_vector(VectorId id) const {
    auto it = vectors_.find(id);
    if (it == vectors_.end()) return nullptr;
    return it->second.data();
}

void HnswIndex::insert(VectorId id, const float* data) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Store the vector data
    vectors_[id] = std::vector<float>(data, data + dimension_);

    int level = random_level();
    nodes_.emplace(id, HnswNode(id, level));

    if (!has_entry_) {
        entry_point_ = id;
        max_level_ = level;
        has_entry_ = true;
        return;
    }

    const float* new_vec = vectors_[id].data();
    VectorId cur_entry = entry_point_;

    // Traverse from the top level down to the level of the new node + 1
    for (int lev = max_level_; lev > level; --lev) {
        auto candidates = search_layer(new_vec, cur_entry, lev, 1);
        if (!candidates.empty()) {
            cur_entry = candidates[0].second;
        }
    }

    // Insert at each level from min(level, max_level_) down to 0
    for (int lev = std::min(level, max_level_); lev >= 0; --lev) {
        auto candidates = search_layer(new_vec, cur_entry, lev, params_.ef_construction);

        uint32_t max_conn = (lev == 0) ? params_.M * 2 : params_.M;
        auto neighbors = select_neighbors(new_vec, candidates, max_conn);

        // Connect the new node to its neighbors
        nodes_.at(id).neighbors(lev) = neighbors;

        // Connect neighbors back to the new node (bidirectional edges)
        for (VectorId neighbor_id : neighbors) {
            auto& neighbor_node = nodes_.at(neighbor_id);
            neighbor_node.neighbors(lev).push_back(id);

            // Prune if over capacity
            if (neighbor_node.neighbors(lev).size() > max_conn) {
                const float* neighbor_vec = get_vector(neighbor_id);
                std::vector<std::pair<float, VectorId>> scored;
                for (VectorId n : neighbor_node.neighbors(lev)) {
                    const float* nv = get_vector(n);
                    if (nv) {
                        scored.emplace_back(dist_func_(neighbor_vec, nv, dimension_), n);
                    }
                }
                auto pruned = select_neighbors(neighbor_vec, scored, max_conn);
                neighbor_node.neighbors(lev) = pruned;
            }
        }

        if (!candidates.empty()) {
            cur_entry = candidates[0].second;
        }
    }

    // Update entry point if new node has a higher level
    if (level > max_level_) {
        entry_point_ = id;
        max_level_ = level;
    }
}

std::vector<SearchResult> HnswIndex::search(const float* query, uint32_t k) const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!has_entry_) return {};

    VectorId cur_entry = entry_point_;

    // Greedy traverse from top to level 1
    for (int lev = max_level_; lev > 0; --lev) {
        auto candidates = search_layer(query, cur_entry, lev, 1);
        if (!candidates.empty()) {
            cur_entry = candidates[0].second;
        }
    }

    // Search at level 0 with ef_search candidates
    uint32_t ef = std::max(params_.ef_search, k);
    auto candidates = search_layer(query, cur_entry, 0, ef);

    // Sort by distance and return top-k
    std::sort(candidates.begin(), candidates.end());

    std::vector<SearchResult> results;
    for (size_t i = 0; i < std::min(static_cast<size_t>(k), candidates.size()); ++i) {
        if (deleted_.count(candidates[i].second) == 0) {
            results.push_back({candidates[i].second, candidates[i].first});
        }
    }
    return results;
}

std::vector<std::pair<float, VectorId>> HnswIndex::search_layer(
    const float* query, VectorId entry, int level, uint32_t ef) const {

    const float* entry_vec = get_vector(entry);
    if (!entry_vec) return {};

    float entry_dist = dist_func_(query, entry_vec, dimension_);

    // Min-heap of candidates (closest first)
    using Pair = std::pair<float, VectorId>;
    std::priority_queue<Pair, std::vector<Pair>, std::greater<Pair>> candidates;
    // Max-heap of results (furthest first)
    std::priority_queue<Pair> results;

    std::unordered_set<VectorId> visited;
    visited.insert(entry);

    candidates.push({entry_dist, entry});
    results.push({entry_dist, entry});

    while (!candidates.empty()) {
        auto [c_dist, c_id] = candidates.top();
        candidates.pop();

        float furthest_dist = results.top().first;
        if (c_dist > furthest_dist) break;

        auto node_it = nodes_.find(c_id);
        if (node_it == nodes_.end()) continue;
        if (level > node_it->second.max_level()) continue;

        const auto& neighbor_ids = node_it->second.neighbors(level);
        for (VectorId neighbor_id : neighbor_ids) {
            if (visited.count(neighbor_id)) continue;
            visited.insert(neighbor_id);

            const float* neighbor_vec = get_vector(neighbor_id);
            if (!neighbor_vec) continue;

            float dist = dist_func_(query, neighbor_vec, dimension_);
            furthest_dist = results.top().first;

            if (dist < furthest_dist || results.size() < ef) {
                candidates.push({dist, neighbor_id});
                results.push({dist, neighbor_id});
                if (results.size() > ef) {
                    results.pop();
                }
            }
        }
    }

    // Convert results to a sorted vector
    std::vector<Pair> result_vec;
    while (!results.empty()) {
        result_vec.push_back(results.top());
        results.pop();
    }
    std::sort(result_vec.begin(), result_vec.end());
    return result_vec;
}

std::vector<VectorId> HnswIndex::select_neighbors(
    const float* /*query*/,
    std::vector<std::pair<float, VectorId>>& candidates,
    uint32_t max_neighbors) const {

    std::sort(candidates.begin(), candidates.end());

    std::vector<VectorId> result;
    for (size_t i = 0; i < std::min(static_cast<size_t>(max_neighbors), candidates.size()); ++i) {
        result.push_back(candidates[i].second);
    }
    return result;
}

void HnswIndex::mark_deleted(VectorId id) {
    std::lock_guard<std::mutex> lock(mutex_);
    deleted_.insert(id);
}

size_t HnswIndex::memory_usage() const {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t total = 0;
    // Vector data
    total += vectors_.size() * dimension_ * sizeof(float);
    // Node neighbor lists
    for (const auto& [id, node] : nodes_) {
        for (int l = 0; l <= node.max_level(); ++l) {
            total += node.neighbors(l).capacity() * sizeof(VectorId);
        }
    }
    return total;
}

size_t HnswIndex::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return nodes_.size() - deleted_.size();
}

} // namespace vdb
