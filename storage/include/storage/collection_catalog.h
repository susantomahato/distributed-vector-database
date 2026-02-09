#pragma once

#include "storage/collection.h"
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace vdb {

class CollectionCatalog {
public:
    bool create(const CollectionSchema& schema);
    bool drop(const std::string& name);
    Collection* get(const std::string& name);
    const Collection* get(const std::string& name) const;
    bool exists(const std::string& name) const;
    std::vector<CollectionInfo> list() const;

private:
    std::unordered_map<std::string, std::unique_ptr<Collection>> collections_;
    mutable std::mutex mutex_;
};

} // namespace vdb
