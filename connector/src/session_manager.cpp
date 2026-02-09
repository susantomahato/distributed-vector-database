#include "connector/session_manager.h"
#include <iostream>

namespace vdb {

SessionManager::SessionManager(CommandDispatcher& dispatcher)
    : dispatcher_(dispatcher) {}

SessionManager::~SessionManager() {
    shutdown();
}

void SessionManager::create_session(int client_fd) {
    std::lock_guard<std::mutex> lock(mutex_);
    cleanup_finished();

    uint64_t session_id = next_id_.fetch_add(1);

    auto st = std::make_unique<SessionThread>();
    st->session = std::make_unique<Session>(
        session_id, TcpConnection(client_fd), dispatcher_);

    auto* raw_st = st.get();
    st->thread = std::thread([raw_st]() {
        raw_st->session->run();
        raw_st->finished = true;
    });
    st->thread.detach();

    sessions_[session_id] = std::move(st);
}

void SessionManager::shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    sessions_.clear();
}

size_t SessionManager::active_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t count = 0;
    for (const auto& [id, st] : sessions_) {
        if (!st->finished) ++count;
    }
    return count;
}

void SessionManager::cleanup_finished() {
    // Called under lock
    std::vector<uint64_t> to_remove;
    for (const auto& [id, st] : sessions_) {
        if (st->finished) {
            to_remove.push_back(id);
        }
    }
    for (uint64_t id : to_remove) {
        sessions_.erase(id);
    }
}

} // namespace vdb
