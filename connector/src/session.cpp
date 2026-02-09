#include "connector/session.h"
#include "connector/command_dispatcher.h"
#include <iostream>

namespace vdb {

Session::Session(uint64_t id, TcpConnection conn, CommandDispatcher& dispatcher)
    : id_(id)
    , conn_(std::move(conn))
    , dispatcher_(dispatcher) {}

void Session::run() {
    std::string line;
    while (conn_.read_line(line)) {
        if (line.empty()) continue;

        std::string response = dispatcher_.dispatch(line);
        if (!conn_.write_response(response)) {
            break;
        }

        // Check if the client sent QUIT
        // The dispatcher returns a specific response for QUIT
        if (response.find("+OK Bye") != std::string::npos) {
            break;
        }
    }

    conn_.close();
}

} // namespace vdb
