add_library(vdb_storage STATIC
    src/storage_engine.cpp
    src/collection.cpp
    src/collection_catalog.cpp
    src/vector_store.cpp
    src/hnsw_index.cpp
    src/hnsw_node.cpp
    src/distance.cpp
    src/wal.cpp
    src/wal_entry.cpp
    src/wal_reader.cpp
    src/id_generator.cpp
)
target_include_directories(vdb_storage PUBLIC include)
target_link_libraries(vdb_storage PUBLIC vdb_core vdb_warnings)
