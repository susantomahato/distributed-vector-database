#include "server/server.h"
#include "core/constants.h"
#include <iostream>

namespace vdb {

Server::Server(ServerConfig config)
    : config_(std::move(config)) {}

Server::~Server() {
    stop();
}

bool Server::start() {
    std::cout << "VectorDB Server v" << VERSION << std::endl;
    std::cout << "Data directory: " << config_.data_directory << std::endl;

    // Initialize storage engine
    StorageConfig storage_config;
    storage_config.data_directory = config_.data_directory;
    storage_ = std::make_unique<StorageEngine>(storage_config);

    Status status = storage_->initialize();
    if (!status.is_ok()) {
        std::cerr << "Failed to initialize storage: " << status.message() << std::endl;
        return false;
    }

    // Create command dispatcher and session manager
    dispatcher_ = std::make_unique<CommandDispatcher>(*storage_);
    session_mgr_ = std::make_unique<SessionManager>(*dispatcher_);

    // Start TCP listener
    listener_ = std::make_unique<TcpListener>(config_.host, config_.port);
    listener_->start([this](int client_fd) {
        session_mgr_->create_session(client_fd);
    });

    return true;
}

void Server::stop() {
    if (listener_) {
        listener_->stop();
    }
    if (session_mgr_) {
        session_mgr_->shutdown();
    }
}

} // namespace vdb
