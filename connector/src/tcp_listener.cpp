#include "connector/tcp_listener.h"
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace vdb {

TcpListener::TcpListener(const std::string& host, uint16_t port)
    : host_(host), port_(port) {}

TcpListener::~TcpListener() {
    stop();
}

void TcpListener::start(std::function<void(int client_fd)> on_accept) {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        std::cerr << "Failed to create socket: " << strerror(errno) << std::endl;
        return;
    }

    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);

    if (inet_pton(AF_INET, host_.c_str(), &addr.sin_addr) <= 0) {
        std::cerr << "Invalid address: " << host_ << std::endl;
        ::close(server_fd_);
        server_fd_ = -1;
        return;
    }

    if (bind(server_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Failed to bind: " << strerror(errno) << std::endl;
        ::close(server_fd_);
        server_fd_ = -1;
        return;
    }

    if (listen(server_fd_, 128) < 0) {
        std::cerr << "Failed to listen: " << strerror(errno) << std::endl;
        ::close(server_fd_);
        server_fd_ = -1;
        return;
    }

    running_ = true;
    std::cout << "Listening on " << host_ << ":" << port_ << std::endl;

    while (running_) {
        struct sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(server_fd_,
                               reinterpret_cast<struct sockaddr*>(&client_addr),
                               &client_len);
        if (client_fd < 0) {
            if (running_) {
                std::cerr << "Accept failed: " << strerror(errno) << std::endl;
            }
            continue;
        }

        on_accept(client_fd);
    }
}

void TcpListener::stop() {
    running_ = false;
    if (server_fd_ >= 0) {
        ::close(server_fd_);
        server_fd_ = -1;
    }
}

} // namespace vdb
