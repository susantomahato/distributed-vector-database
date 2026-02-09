#pragma once

#include <string>

namespace vdb {

class TcpConnection {
public:
    explicit TcpConnection(int fd);
    ~TcpConnection();

    TcpConnection(TcpConnection&& other) noexcept;
    TcpConnection& operator=(TcpConnection&& other) noexcept;

    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;

    bool read_line(std::string& line);
    bool write_response(const std::string& response);

    void close();
    int fd() const { return fd_; }

private:
    int fd_;
    std::string read_buffer_;
};

} // namespace vdb
