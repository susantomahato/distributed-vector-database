#include "storage/wal_reader.h"
#include <fstream>
#include <vector>

namespace vdb {

WalReader::WalReader(const std::string& wal_path)
    : path_(wal_path) {}

uint64_t WalReader::replay(std::function<void(const WalEntry&)> visitor) {
    std::ifstream file(path_, std::ios::binary);
    if (!file.is_open()) return 0;

    // Read entire file into memory
    file.seekg(0, std::ios::end);
    size_t file_size = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    if (file_size == 0) return 0;

    std::vector<uint8_t> data(file_size);
    file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(file_size));

    uint64_t max_seq = 0;
    size_t offset = 0;

    while (offset < file_size) {
        WalEntry entry;
        size_t consumed = WalEntry::deserialize(data.data() + offset,
                                                 file_size - offset, entry);
        if (consumed == 0) break; // Corrupt or incomplete entry

        visitor(entry);
        if (entry.sequence_number > max_seq) {
            max_seq = entry.sequence_number;
        }
        offset += consumed;
    }

    return max_seq;
}

} // namespace vdb
