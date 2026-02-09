#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

namespace vdb {

class TcpListener {
public:
    TcpListener(const std::string& host, uint16_t port);
    ~TcpListener();

    void start(std::function<void(int client_fd)> on_accept);
    void stop();

private:
    std::string host_;
    uint16_t port_;
    int server_fd_ = -1;
    std::atomic<bool> running_{false};
};

} // namespace vdb
