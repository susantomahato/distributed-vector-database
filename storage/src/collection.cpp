#include "storage/collection.h"

namespace vdb {

Collection::Collection(const CollectionSchema& schema)
    : schema_(schema)
    , store_(schema.dimension)
    , index_(schema.dimension, schema.metric) {}

VectorId Collection::insert(const Vector& vec) {
    VectorId id = id_gen_.next();
    store_.put(id, vec.data.data());
    index_.insert(id, vec.data.data());
    return id;
}

void Collection::insert_with_id(VectorId id, const Vector& vec) {
    store_.put(id, vec.data.data());
    index_.insert(id, vec.data.data());
    // Ensure id_gen_ stays ahead
    if (id >= id_gen_.current()) {
        id_gen_.set_next(id + 1);
    }
}

bool Collection::remove(VectorId id) {
    if (!store_.contains(id)) return false;
    store_.remove(id);
    index_.mark_deleted(id);
    return true;
}

std::vector<SearchResult> Collection::search(const Vector& query, uint32_t k) const {
    return index_.search(query.data.data(), k);
}

uint64_t Collection::vector_count() const {
    return store_.size();
}

size_t Collection::index_memory_usage() const {
    return index_.memory_usage();
}

} // namespace vdb
