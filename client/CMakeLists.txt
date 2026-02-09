add_executable(vsql
    src/main.cpp
    src/vsql_client.cpp
    src/command_parser.cpp
    src/result_formatter.cpp
)
target_include_directories(vsql PRIVATE include)
target_link_libraries(vsql PRIVATE vdb_core vdb_warnings)
