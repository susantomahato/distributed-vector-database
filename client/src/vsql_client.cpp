#include "client/vsql_client.h"
#include <algorithm>
#include <arpa/inet.h>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace vdb {

VsqlClient::VsqlClient(const std::string& host, uint16_t port)
    : host_(host), port_(port) {}

VsqlClient::~VsqlClient() {
    disconnect();
}

bool VsqlClient::connect() {
    fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (fd_ < 0) return false;

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);

    if (inet_pton(AF_INET, host_.c_str(), &addr.sin_addr) <= 0) {
        ::close(fd_);
        fd_ = -1;
        return false;
    }

    if (::connect(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(fd_);
        fd_ = -1;
        return false;
    }

    return true;
}

void VsqlClient::disconnect() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

bool VsqlClient::is_connected() const {
    return fd_ >= 0;
}

bool VsqlClient::read_line(std::string& line) {
    while (true) {
        size_t newline_pos = read_buffer_.find('\n');
        if (newline_pos != std::string::npos) {
            line = read_buffer_.substr(0, newline_pos);
            read_buffer_.erase(0, newline_pos + 1);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            return true;
        }

        char buf[4096];
        ssize_t n = recv(fd_, buf, sizeof(buf), 0);
        if (n <= 0) return false;
        read_buffer_.append(buf, static_cast<size_t>(n));
    }
}

bool VsqlClient::write_line(const std::string& line) {
    std::string data = line + "\n";
    size_t total_sent = 0;
    while (total_sent < data.size()) {
        ssize_t n = send(fd_, data.data() + total_sent,
                         data.size() - total_sent, MSG_NOSIGNAL);
        if (n <= 0) return false;
        total_sent += static_cast<size_t>(n);
    }
    return true;
}

std::string VsqlClient::execute(const std::string& command) {
    if (!write_line(command)) {
        return "-ERR Connection lost\n";
    }

    // Determine if this command produces multi-line responses
    bool is_multiline = false;
    {
        std::string upper_cmd = command;
        std::transform(upper_cmd.begin(), upper_cmd.end(), upper_cmd.begin(), ::toupper);
        // SEARCH and SHOW COLLECTIONS produce counted multi-line responses
        is_multiline = (upper_cmd.find("SEARCH") == 0 ||
                        upper_cmd.find("SHOW") == 0);
    }

    std::string first_line;
    if (!read_line(first_line)) {
        return "-ERR Connection lost\n";
    }

    std::string result = first_line + "\n";

    // Only attempt to read extra lines for commands that produce multi-line output
    if (is_multiline && first_line.size() > 4 && first_line.substr(0, 3) == "+OK") {
        std::string after_ok = first_line.substr(4);
        try {
            size_t count = std::stoull(after_ok);
            for (size_t i = 0; i < count; ++i) {
                std::string extra_line;
                if (!read_line(extra_line)) break;
                result += extra_line + "\n";
            }
        } catch (...) {
            // Not a count - single line response
        }
    }

    return result;
}

} // namespace vdb
