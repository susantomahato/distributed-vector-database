#include "storage/wal.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace vdb {

WriteAheadLog::WriteAheadLog(const std::string& directory)
    : directory_(directory)
    , file_path_(directory + "/wal.bin") {
    fs::create_directories(directory);
    file_.open(file_path_, std::ios::binary | std::ios::app);
    if (!file_.is_open()) {
        std::cerr << "Failed to open WAL file: " << file_path_ << std::endl;
    }
}

WriteAheadLog::~WriteAheadLog() {
    if (file_.is_open()) {
        file_.close();
    }
}

uint64_t WriteAheadLog::append(WalOpType op, const std::vector<uint8_t>& payload) {
    std::lock_guard<std::mutex> lock(mutex_);

    WalEntry entry;
    entry.op_type = op;
    entry.sequence_number = ++sequence_number_;
    entry.payload = payload;

    auto bytes = entry.serialize();
    file_.write(reinterpret_cast<const char*>(bytes.data()),
                static_cast<std::streamsize>(bytes.size()));
    file_.flush();

    return entry.sequence_number;
}

void WriteAheadLog::sync() {
    std::lock_guard<std::mutex> lock(mutex_);
    file_.flush();
}

void WriteAheadLog::truncate() {
    std::lock_guard<std::mutex> lock(mutex_);
    file_.close();
    file_.open(file_path_, std::ios::binary | std::ios::trunc);
    sequence_number_ = 0;
}

uint64_t WriteAheadLog::current_sequence() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return sequence_number_;
}

std::string WriteAheadLog::path() const {
    return file_path_;
}

} // namespace vdb
