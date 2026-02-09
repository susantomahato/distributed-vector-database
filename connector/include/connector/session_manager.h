#pragma once

#include "connector/command_dispatcher.h"
#include "connector/session.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace vdb {

class SessionManager {
public:
    explicit SessionManager(CommandDispatcher& dispatcher);
    ~SessionManager();

    void create_session(int client_fd);
    void shutdown();
    size_t active_count() const;

private:
    void cleanup_finished();

    CommandDispatcher& dispatcher_;
    std::atomic<uint64_t> next_id_{1};

    struct SessionThread {
        std::unique_ptr<Session> session;
        std::thread thread;
        std::atomic<bool> finished{false};
    };

    std::unordered_map<uint64_t, std::unique_ptr<SessionThread>> sessions_;
    mutable std::mutex mutex_;
};

} // namespace vdb
