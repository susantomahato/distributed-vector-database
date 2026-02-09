#include "connector/tcp_connection.h"
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>

namespace vdb {

TcpConnection::TcpConnection(int fd) : fd_(fd) {}

TcpConnection::~TcpConnection() {
    close();
}

TcpConnection::TcpConnection(TcpConnection&& other) noexcept
    : fd_(other.fd_)
    , read_buffer_(std::move(other.read_buffer_)) {
    other.fd_ = -1;
}

TcpConnection& TcpConnection::operator=(TcpConnection&& other) noexcept {
    if (this != &other) {
        close();
        fd_ = other.fd_;
        read_buffer_ = std::move(other.read_buffer_);
        other.fd_ = -1;
    }
    return *this;
}

bool TcpConnection::read_line(std::string& line) {
    while (true) {
        // Check if we already have a complete line in the buffer
        size_t newline_pos = read_buffer_.find('\n');
        if (newline_pos != std::string::npos) {
            line = read_buffer_.substr(0, newline_pos);
            read_buffer_.erase(0, newline_pos + 1);
            // Remove trailing \r if present
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            return true;
        }

        // Read more data
        char buf[4096];
        ssize_t n = recv(fd_, buf, sizeof(buf), 0);
        if (n <= 0) return false; // Disconnected or error

        read_buffer_.append(buf, static_cast<size_t>(n));
    }
}

bool TcpConnection::write_response(const std::string& response) {
    size_t total_sent = 0;
    while (total_sent < response.size()) {
        ssize_t n = send(fd_, response.data() + total_sent,
                         response.size() - total_sent, MSG_NOSIGNAL);
        if (n <= 0) return false;
        total_sent += static_cast<size_t>(n);
    }
    return true;
}

void TcpConnection::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

} // namespace vdb
