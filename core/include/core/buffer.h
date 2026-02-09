#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace vdb {

class ByteBuffer {
public:
    ByteBuffer() = default;
    explicit ByteBuffer(size_t initial_capacity);
    explicit ByteBuffer(const std::vector<uint8_t>& data);

    void write_u8(uint8_t val);
    void write_u32(uint32_t val);
    void write_u64(uint64_t val);
    void write_float(float val);
    void write_string(const std::string& val);
    void write_bytes(const uint8_t* data, size_t len);

    uint8_t read_u8();
    uint32_t read_u32();
    uint64_t read_u64();
    float read_float();
    std::string read_string();
    void read_bytes(uint8_t* out, size_t len);

    const uint8_t* data() const { return data_.data(); }
    size_t size() const { return data_.size(); }
    size_t remaining() const { return data_.size() - read_pos_; }
    bool has_remaining() const { return read_pos_ < data_.size(); }

    const std::vector<uint8_t>& raw() const { return data_; }

private:
    std::vector<uint8_t> data_;
    size_t read_pos_ = 0;
};

} // namespace vdb
