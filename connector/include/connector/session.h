#pragma once

#include "connector/tcp_connection.h"
#include <cstdint>
#include <string>

namespace vdb {

class CommandDispatcher;

class Session {
public:
    Session(uint64_t id, TcpConnection conn, CommandDispatcher& dispatcher);

    void run();
    uint64_t id() const { return id_; }

private:
    uint64_t id_;
    TcpConnection conn_;
    CommandDispatcher& dispatcher_;
};

} // namespace vdb
