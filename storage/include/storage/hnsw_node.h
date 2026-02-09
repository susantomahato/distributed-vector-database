#pragma once

#include "core/types.h"
#include <vector>

namespace vdb {

class HnswNode {
public:
    HnswNode(VectorId id, int max_level);

    VectorId id() const { return id_; }
    int max_level() const { return max_level_; }

    std::vector<VectorId>& neighbors(int level) { return neighbors_[level]; }
    const std::vector<VectorId>& neighbors(int level) const { return neighbors_[level]; }

private:
    VectorId id_;
    int max_level_;
    std::vector<std::vector<VectorId>> neighbors_;
};

} // namespace vdb
