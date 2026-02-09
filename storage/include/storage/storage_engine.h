#pragma once

#include "core/error.h"
#include "core/types.h"
#include "storage/collection_catalog.h"
#include "storage/wal.h"
#include <memory>
#include <string>
#include <vector>

namespace vdb {

struct StorageConfig {
    std::string data_directory = "./vdb_data";
    bool sync_on_write = false;
};

class StorageEngine {
public:
    explicit StorageEngine(StorageConfig config = {});
    ~StorageEngine();

    Status initialize();

    Status create_collection(const std::string& name, Dimension dim, MetricType metric);
    Status drop_collection(const std::string& name);
    std::vector<CollectionInfo> list_collections() const;
    Status describe_collection(const std::string& name, CollectionInfo& out) const;

    Status insert_vector(const std::string& collection, const Vector& vec, VectorId& out_id);
    Status delete_vector(const std::string& collection, VectorId id);
    Status search(const std::string& collection, const Vector& query, uint32_t limit,
                  std::vector<SearchResult>& results) const;

private:
    void apply_wal_entry(const WalEntry& entry);

    StorageConfig config_;
    std::unique_ptr<WriteAheadLog> wal_;
    CollectionCatalog catalog_;
};

} // namespace vdb
