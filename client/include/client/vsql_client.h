#pragma once

#include <cstdint>
#include <string>

namespace vdb {

class VsqlClient {
public:
    VsqlClient(const std::string& host, uint16_t port);
    ~VsqlClient();

    bool connect();
    void disconnect();
    bool is_connected() const;

    // Send a command and receive the full response (may be multi-line)
    std::string execute(const std::string& command);

private:
    bool read_line(std::string& line);
    bool write_line(const std::string& line);

    std::string host_;
    uint16_t port_;
    int fd_ = -1;
    std::string read_buffer_;
};

} // namespace vdb
