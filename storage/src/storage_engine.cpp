#include "storage/storage_engine.h"
#include "storage/wal_reader.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace vdb {

StorageEngine::StorageEngine(StorageConfig config)
    : config_(std::move(config)) {}

StorageEngine::~StorageEngine() = default;

Status StorageEngine::initialize() {
    try {
        fs::create_directories(config_.data_directory);
    } catch (const std::exception& e) {
        return Status::error(ErrorCode::IO_ERROR,
            std::string("Failed to create data directory: ") + e.what());
    }

    wal_ = std::make_unique<WriteAheadLog>(config_.data_directory);

    // Replay WAL for recovery
    std::string wal_path = wal_->path();
    if (fs::exists(wal_path) && fs::file_size(wal_path) > 0) {
        WalReader reader(wal_path);
        uint64_t max_seq = reader.replay([this](const WalEntry& entry) {
            apply_wal_entry(entry);
        });

        std::cout << "[StorageEngine] Recovered " << max_seq << " WAL entries" << std::endl;
    }

    return Status::ok();
}

void StorageEngine::apply_wal_entry(const WalEntry& entry) {
    switch (entry.op_type) {
        case WalOpType::CREATE_COLLECTION: {
            auto p = decode_create_collection(entry.payload);
            CollectionSchema schema{p.name, p.dim, p.metric};
            catalog_.create(schema);
            break;
        }
        case WalOpType::DROP_COLLECTION: {
            auto p = decode_drop_collection(entry.payload);
            catalog_.drop(p.name);
            break;
        }
        case WalOpType::INSERT_VECTOR: {
            auto p = decode_insert_vector(entry.payload);
            Collection* coll = catalog_.get(p.collection);
            if (coll) {
                Vector vec;
                vec.data = std::move(p.data);
                coll->insert_with_id(p.id, vec);
            }
            break;
        }
        case WalOpType::DELETE_VECTOR: {
            auto p = decode_delete_vector(entry.payload);
            Collection* coll = catalog_.get(p.collection);
            if (coll) {
                coll->remove(p.id);
            }
            break;
        }
    }
}

Status StorageEngine::create_collection(const std::string& name, Dimension dim, MetricType metric) {
    if (catalog_.exists(name)) {
        return Status::error(ErrorCode::COLLECTION_ALREADY_EXISTS,
            "Collection '" + name + "' already exists");
    }

    // Log to WAL first
    auto payload = encode_create_collection_payload(name, dim, metric);
    wal_->append(WalOpType::CREATE_COLLECTION, payload);
    if (config_.sync_on_write) wal_->sync();

    CollectionSchema schema{name, dim, metric};
    catalog_.create(schema);

    return Status::ok();
}

Status StorageEngine::drop_collection(const std::string& name) {
    if (!catalog_.exists(name)) {
        return Status::error(ErrorCode::COLLECTION_NOT_FOUND,
            "Collection '" + name + "' not found");
    }

    auto payload = encode_drop_collection_payload(name);
    wal_->append(WalOpType::DROP_COLLECTION, payload);
    if (config_.sync_on_write) wal_->sync();

    catalog_.drop(name);

    return Status::ok();
}

std::vector<CollectionInfo> StorageEngine::list_collections() const {
    return catalog_.list();
}

Status StorageEngine::describe_collection(const std::string& name, CollectionInfo& out) const {
    const Collection* coll = catalog_.get(name);
    if (!coll) {
        return Status::error(ErrorCode::COLLECTION_NOT_FOUND,
            "Collection '" + name + "' not found");
    }

    out.name = name;
    out.dimension = coll->schema().dimension;
    out.metric = coll->schema().metric;
    out.vector_count = coll->vector_count();
    out.index_size = coll->index_memory_usage();

    return Status::ok();
}

Status StorageEngine::insert_vector(const std::string& collection, const Vector& vec, VectorId& out_id) {
    Collection* coll = catalog_.get(collection);
    if (!coll) {
        return Status::error(ErrorCode::COLLECTION_NOT_FOUND,
            "Collection '" + collection + "' not found");
    }

    if (vec.dimension() != coll->schema().dimension) {
        return Status::error(ErrorCode::DIMENSION_MISMATCH,
            "Expected dimension " + std::to_string(coll->schema().dimension)
            + " but got " + std::to_string(vec.dimension()));
    }

    // Generate ID first so we can log it
    out_id = coll->insert(vec);

    // Log to WAL
    auto payload = encode_insert_vector_payload(collection, out_id,
                                                 vec.data.data(), vec.dimension());
    wal_->append(WalOpType::INSERT_VECTOR, payload);
    if (config_.sync_on_write) wal_->sync();

    return Status::ok();
}

Status StorageEngine::delete_vector(const std::string& collection, VectorId id) {
    Collection* coll = catalog_.get(collection);
    if (!coll) {
        return Status::error(ErrorCode::COLLECTION_NOT_FOUND,
            "Collection '" + collection + "' not found");
    }

    if (!coll->remove(id)) {
        return Status::error(ErrorCode::VECTOR_NOT_FOUND,
            "Vector " + std::to_string(id) + " not found");
    }

    auto payload = encode_delete_vector_payload(collection, id);
    wal_->append(WalOpType::DELETE_VECTOR, payload);
    if (config_.sync_on_write) wal_->sync();

    return Status::ok();
}

Status StorageEngine::search(const std::string& collection, const Vector& query, uint32_t limit,
                              std::vector<SearchResult>& results) const {
    const Collection* coll = catalog_.get(collection);
    if (!coll) {
        return Status::error(ErrorCode::COLLECTION_NOT_FOUND,
            "Collection '" + collection + "' not found");
    }

    if (query.dimension() != coll->schema().dimension) {
        return Status::error(ErrorCode::DIMENSION_MISMATCH,
            "Expected dimension " + std::to_string(coll->schema().dimension)
            + " but got " + std::to_string(query.dimension()));
    }

    results = coll->search(query, limit);

    return Status::ok();
}

} // namespace vdb
