#include "storage/storage_engine.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <unistd.h>

namespace fs = std::filesystem;

int main() {
    // Use a temporary directory for testing
    std::string test_dir = "/tmp/vdb_test_" + std::to_string(getpid());

    {
        vdb::StorageConfig config;
        config.data_directory = test_dir;

        vdb::StorageEngine engine(config);
        vdb::Status status = engine.initialize();
        assert(status.is_ok());

        // Create a collection
        status = engine.create_collection("test_vectors", 3, vdb::MetricType::L2);
        assert(status.is_ok());

        // Duplicate create should fail
        status = engine.create_collection("test_vectors", 3, vdb::MetricType::L2);
        assert(!status.is_ok());

        // List collections
        auto collections = engine.list_collections();
        assert(collections.size() == 1);
        assert(collections[0].name == "test_vectors");
        assert(collections[0].dimension == 3);

        // Insert vectors
        vdb::Vector v1;
        v1.data = {1.0f, 0.0f, 0.0f};
        vdb::VectorId id1;
        status = engine.insert_vector("test_vectors", v1, id1);
        assert(status.is_ok());
        assert(id1 > 0);

        vdb::Vector v2;
        v2.data = {0.0f, 1.0f, 0.0f};
        vdb::VectorId id2;
        status = engine.insert_vector("test_vectors", v2, id2);
        assert(status.is_ok());
        assert(id2 > id1);

        vdb::Vector v3;
        v3.data = {0.0f, 0.0f, 1.0f};
        vdb::VectorId id3;
        status = engine.insert_vector("test_vectors", v3, id3);
        assert(status.is_ok());

        // Dimension mismatch
        vdb::Vector wrong_dim;
        wrong_dim.data = {1.0f, 2.0f};
        vdb::VectorId id_fail;
        status = engine.insert_vector("test_vectors", wrong_dim, id_fail);
        assert(!status.is_ok());

        // Insert into non-existent collection
        status = engine.insert_vector("nonexistent", v1, id_fail);
        assert(!status.is_ok());

        // Search
        vdb::Vector query;
        query.data = {1.0f, 0.1f, 0.0f};
        std::vector<vdb::SearchResult> results;
        status = engine.search("test_vectors", query, 2, results);
        assert(status.is_ok());
        assert(!results.empty());
        assert(results[0].id == id1); // Closest to [1,0,0]

        std::cout << "Search results:" << std::endl;
        for (const auto& r : results) {
            std::cout << "  id=" << r.id << " dist=" << r.distance << std::endl;
        }

        // Describe
        vdb::CollectionInfo info;
        status = engine.describe_collection("test_vectors", info);
        assert(status.is_ok());
        assert(info.vector_count == 3);
        assert(info.dimension == 3);

        // Delete
        status = engine.delete_vector("test_vectors", id2);
        assert(status.is_ok());

        // Delete non-existent
        status = engine.delete_vector("test_vectors", 9999);
        assert(!status.is_ok());

        // Drop collection
        status = engine.drop_collection("test_vectors");
        assert(status.is_ok());

        // Drop non-existent
        status = engine.drop_collection("test_vectors");
        assert(!status.is_ok());

        collections = engine.list_collections();
        assert(collections.empty());
    }

    // Test WAL recovery: create engine, insert data, destroy, re-create
    {
        vdb::StorageConfig config;
        config.data_directory = test_dir;

        // First engine session
        {
            vdb::StorageEngine engine(config);
            engine.initialize();
            engine.create_collection("recovery_test", 2, vdb::MetricType::L2);

            vdb::Vector v;
            v.data = {1.0f, 2.0f};
            vdb::VectorId id;
            engine.insert_vector("recovery_test", v, id);

            v.data = {3.0f, 4.0f};
            engine.insert_vector("recovery_test", v, id);
        }

        // Second engine session (should recover from WAL)
        {
            vdb::StorageEngine engine(config);
            engine.initialize();

            auto collections = engine.list_collections();
            assert(collections.size() == 1);
            assert(collections[0].name == "recovery_test");
            assert(collections[0].vector_count == 2);

            std::cout << "WAL recovery successful!" << std::endl;
        }
    }

    // Cleanup
    fs::remove_all(test_dir);

    std::cout << "All storage engine tests passed!" << std::endl;
    return 0;
}
