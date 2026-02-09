add_library(vdb_core STATIC
    src/types.cpp
    src/protocol.cpp
    src/buffer.cpp
    src/error.cpp
)
target_include_directories(vdb_core PUBLIC include)
target_link_libraries(vdb_core PUBLIC vdb_warnings)
