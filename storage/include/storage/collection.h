#pragma once

#include "core/types.h"
#include "storage/hnsw_index.h"
#include "storage/id_generator.h"
#include "storage/vector_store.h"

namespace vdb {

class Collection {
public:
    explicit Collection(const CollectionSchema& schema);

    const CollectionSchema& schema() const { return schema_; }

    VectorId insert(const Vector& vec);
    void insert_with_id(VectorId id, const Vector& vec);
    bool remove(VectorId id);
    std::vector<SearchResult> search(const Vector& query, uint32_t k) const;

    uint64_t vector_count() const;
    size_t index_memory_usage() const;

private:
    CollectionSchema schema_;
    IdGenerator id_gen_;
    VectorStore store_;
    HnswIndex index_;
};

} // namespace vdb
