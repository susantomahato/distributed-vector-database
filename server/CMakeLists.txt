add_executable(vdb-server
    src/main.cpp
    src/server.cpp
)
target_include_directories(vdb-server PRIVATE include)
target_link_libraries(vdb-server PRIVATE vdb_connector vdb_storage vdb_core vdb_warnings pthread)
