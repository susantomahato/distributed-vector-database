#pragma once

#include "connector/command_dispatcher.h"
#include "connector/session_manager.h"
#include "connector/tcp_listener.h"
#include "storage/storage_engine.h"
#include <cstdint>
#include <memory>
#include <string>

namespace vdb {

struct ServerConfig {
    std::string host = "127.0.0.1";
    uint16_t port = 7700;
    std::string data_directory = "./vdb_data";
};

class Server {
public:
    explicit Server(ServerConfig config = {});
    ~Server();

    bool start();
    void stop();

private:
    ServerConfig config_;
    std::unique_ptr<StorageEngine> storage_;
    std::unique_ptr<CommandDispatcher> dispatcher_;
    std::unique_ptr<SessionManager> session_mgr_;
    std::unique_ptr<TcpListener> listener_;
};

} // namespace vdb
