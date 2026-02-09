#pragma once

#include "core/types.h"
#include <unordered_map>
#include <vector>

namespace vdb {

class VectorStore {
public:
    explicit VectorStore(Dimension dim);

    void put(VectorId id, const float* data);
    bool remove(VectorId id);
    const float* get(VectorId id) const;
    bool contains(VectorId id) const;
    uint64_t size() const;

private:
    Dimension dimension_;
    std::unordered_map<VectorId, std::vector<float>> data_;
};

} // namespace vdb
