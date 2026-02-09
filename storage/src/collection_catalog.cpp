#include "storage/collection_catalog.h"

namespace vdb {

bool CollectionCatalog::create(const CollectionSchema& schema) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (collections_.count(schema.name)) return false;
    collections_[schema.name] = std::make_unique<Collection>(schema);
    return true;
}

bool CollectionCatalog::drop(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    return collections_.erase(name) > 0;
}

Collection* CollectionCatalog::get(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = collections_.find(name);
    if (it == collections_.end()) return nullptr;
    return it->second.get();
}

const Collection* CollectionCatalog::get(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = collections_.find(name);
    if (it == collections_.end()) return nullptr;
    return it->second.get();
}

bool CollectionCatalog::exists(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return collections_.count(name) > 0;
}

std::vector<CollectionInfo> CollectionCatalog::list() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<CollectionInfo> result;
    for (const auto& [name, coll] : collections_) {
        CollectionInfo info;
        info.name = name;
        info.dimension = coll->schema().dimension;
        info.metric = coll->schema().metric;
        info.vector_count = coll->vector_count();
        info.index_size = coll->index_memory_usage();
        result.push_back(info);
    }
    return result;
}

} // namespace vdb
