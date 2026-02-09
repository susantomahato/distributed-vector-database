#pragma once

#include "core/types.h"
#include <atomic>

namespace vdb {

class IdGenerator {
public:
    IdGenerator() : next_id_(1) {}

    VectorId next() { return next_id_.fetch_add(1); }

    void set_next(VectorId id) { next_id_.store(id); }

    VectorId current() const { return next_id_.load(); }

private:
    std::atomic<VectorId> next_id_;
};

} // namespace vdb
