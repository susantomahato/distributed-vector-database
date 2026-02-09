add_library(vdb_connector STATIC
    src/tcp_listener.cpp
    src/tcp_connection.cpp
    src/session.cpp
    src/session_manager.cpp
    src/command_dispatcher.cpp
)
target_include_directories(vdb_connector PUBLIC include)
target_link_libraries(vdb_connector PUBLIC vdb_core vdb_storage vdb_warnings)
