#pragma once

#include "storage/wal_entry.h"
#include <functional>
#include <string>

namespace vdb {

class WalReader {
public:
    explicit WalReader(const std::string& wal_path);

    uint64_t replay(std::function<void(const WalEntry&)> visitor);

private:
    std::string path_;
};

} // namespace vdb
