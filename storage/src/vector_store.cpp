#include "storage/vector_store.h"

namespace vdb {

VectorStore::VectorStore(Dimension dim) : dimension_(dim) {}

void VectorStore::put(VectorId id, const float* data) {
    data_[id] = std::vector<float>(data, data + dimension_);
}

bool VectorStore::remove(VectorId id) {
    return data_.erase(id) > 0;
}

const float* VectorStore::get(VectorId id) const {
    auto it = data_.find(id);
    if (it == data_.end()) return nullptr;
    return it->second.data();
}

bool VectorStore::contains(VectorId id) const {
    return data_.count(id) > 0;
}

uint64_t VectorStore::size() const {
    return data_.size();
}

} // namespace vdb
