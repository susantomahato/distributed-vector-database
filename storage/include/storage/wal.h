#pragma once

#include "storage/wal_entry.h"
#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>

namespace vdb {

class WriteAheadLog {
public:
    explicit WriteAheadLog(const std::string& directory);
    ~WriteAheadLog();

    uint64_t append(WalOpType op, const std::vector<uint8_t>& payload);
    void sync();
    void truncate();
    uint64_t current_sequence() const;
    std::string path() const;

private:
    std::string directory_;
    std::string file_path_;
    std::ofstream file_;
    uint64_t sequence_number_ = 0;
    mutable std::mutex mutex_;
};

} // namespace vdb
