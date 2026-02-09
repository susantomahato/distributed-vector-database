#include "core/buffer.h"
#include <stdexcept>

namespace vdb {

ByteBuffer::ByteBuffer(size_t initial_capacity) {
    data_.reserve(initial_capacity);
}

ByteBuffer::ByteBuffer(const std::vector<uint8_t>& data)
    : data_(data) {}

void ByteBuffer::write_u8(uint8_t val) {
    data_.push_back(val);
}

void ByteBuffer::write_u32(uint32_t val) {
    data_.push_back(static_cast<uint8_t>(val & 0xFF));
    data_.push_back(static_cast<uint8_t>((val >> 8) & 0xFF));
    data_.push_back(static_cast<uint8_t>((val >> 16) & 0xFF));
    data_.push_back(static_cast<uint8_t>((val >> 24) & 0xFF));
}

void ByteBuffer::write_u64(uint64_t val) {
    for (int i = 0; i < 8; ++i) {
        data_.push_back(static_cast<uint8_t>((val >> (i * 8)) & 0xFF));
    }
}

void ByteBuffer::write_float(float val) {
    uint32_t bits;
    std::memcpy(&bits, &val, sizeof(bits));
    write_u32(bits);
}

void ByteBuffer::write_string(const std::string& val) {
    write_u32(static_cast<uint32_t>(val.size()));
    write_bytes(reinterpret_cast<const uint8_t*>(val.data()), val.size());
}

void ByteBuffer::write_bytes(const uint8_t* data, size_t len) {
    data_.insert(data_.end(), data, data + len);
}

uint8_t ByteBuffer::read_u8() {
    if (read_pos_ >= data_.size()) throw std::runtime_error("buffer underflow");
    return data_[read_pos_++];
}

uint32_t ByteBuffer::read_u32() {
    if (read_pos_ + 4 > data_.size()) throw std::runtime_error("buffer underflow");
    uint32_t val = 0;
    for (int i = 0; i < 4; ++i) {
        val |= static_cast<uint32_t>(data_[read_pos_++]) << (i * 8);
    }
    return val;
}

uint64_t ByteBuffer::read_u64() {
    if (read_pos_ + 8 > data_.size()) throw std::runtime_error("buffer underflow");
    uint64_t val = 0;
    for (int i = 0; i < 8; ++i) {
        val |= static_cast<uint64_t>(data_[read_pos_++]) << (i * 8);
    }
    return val;
}

float ByteBuffer::read_float() {
    uint32_t bits = read_u32();
    float val;
    std::memcpy(&val, &bits, sizeof(val));
    return val;
}

std::string ByteBuffer::read_string() {
    uint32_t len = read_u32();
    if (read_pos_ + len > data_.size()) throw std::runtime_error("buffer underflow");
    std::string result(reinterpret_cast<const char*>(&data_[read_pos_]), len);
    read_pos_ += len;
    return result;
}

void ByteBuffer::read_bytes(uint8_t* out, size_t len) {
    if (read_pos_ + len > data_.size()) throw std::runtime_error("buffer underflow");
    std::memcpy(out, &data_[read_pos_], len);
    read_pos_ += len;
}

} // namespace vdb
