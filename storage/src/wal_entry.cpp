#include "storage/wal_entry.h"
#include "core/buffer.h"
#include <cstring>

namespace vdb {

// CRC32 lookup table (standard polynomial 0xEDB88320)
static uint32_t crc32_table[256];
static bool crc32_table_initialized = false;

static void init_crc32_table() {
    if (crc32_table_initialized) return;
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t crc = i;
        for (int j = 0; j < 8; ++j) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;
            else
                crc >>= 1;
        }
        crc32_table[i] = crc;
    }
    crc32_table_initialized = true;
}

uint32_t crc32(const uint8_t* data, size_t length) {
    init_crc32_table();
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc = crc32_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFF;
}

std::vector<uint8_t> WalEntry::serialize() const {
    // Build the body: OpType(1) + SeqNum(8) + Payload(var)
    std::vector<uint8_t> body;
    body.push_back(static_cast<uint8_t>(op_type));

    // Sequence number (little-endian)
    for (int i = 0; i < 8; ++i) {
        body.push_back(static_cast<uint8_t>((sequence_number >> (i * 8)) & 0xFF));
    }

    body.insert(body.end(), payload.begin(), payload.end());

    uint32_t len = static_cast<uint32_t>(body.size());
    uint32_t computed_crc = crc32(body.data(), body.size());

    // Final format: CRC(4) + Length(4) + Body(var)
    std::vector<uint8_t> result;
    result.reserve(8 + body.size());

    for (int i = 0; i < 4; ++i)
        result.push_back(static_cast<uint8_t>((computed_crc >> (i * 8)) & 0xFF));
    for (int i = 0; i < 4; ++i)
        result.push_back(static_cast<uint8_t>((len >> (i * 8)) & 0xFF));

    result.insert(result.end(), body.begin(), body.end());
    return result;
}

size_t WalEntry::deserialize(const uint8_t* data, size_t available, WalEntry& out) {
    if (available < 8) return 0; // Need at least CRC + Length

    uint32_t stored_crc = 0;
    for (int i = 0; i < 4; ++i)
        stored_crc |= static_cast<uint32_t>(data[i]) << (i * 8);

    uint32_t len = 0;
    for (int i = 0; i < 4; ++i)
        len |= static_cast<uint32_t>(data[4 + i]) << (i * 8);

    if (available < 8 + len) return 0; // Incomplete entry

    // Verify CRC
    uint32_t computed_crc = crc32(data + 8, len);
    if (computed_crc != stored_crc) return 0; // Corrupt entry

    // Parse body
    const uint8_t* body = data + 8;
    if (len < 9) return 0; // Need at least OpType(1) + SeqNum(8)

    out.crc = stored_crc;
    out.length = len;
    out.op_type = static_cast<WalOpType>(body[0]);

    out.sequence_number = 0;
    for (int i = 0; i < 8; ++i)
        out.sequence_number |= static_cast<uint64_t>(body[1 + i]) << (i * 8);

    out.payload.assign(body + 9, body + len);

    return 8 + len;
}

// Payload encoders using ByteBuffer
std::vector<uint8_t> encode_create_collection_payload(
    const std::string& name, Dimension dim, MetricType metric) {
    ByteBuffer buf;
    buf.write_string(name);
    buf.write_u32(dim);
    buf.write_u8(static_cast<uint8_t>(metric));
    return buf.raw();
}

std::vector<uint8_t> encode_drop_collection_payload(const std::string& name) {
    ByteBuffer buf;
    buf.write_string(name);
    return buf.raw();
}

std::vector<uint8_t> encode_insert_vector_payload(
    const std::string& collection, VectorId id, const float* data, Dimension dim) {
    ByteBuffer buf;
    buf.write_string(collection);
    buf.write_u64(id);
    buf.write_u32(dim);
    for (Dimension i = 0; i < dim; ++i) {
        buf.write_float(data[i]);
    }
    return buf.raw();
}

std::vector<uint8_t> encode_delete_vector_payload(
    const std::string& collection, VectorId id) {
    ByteBuffer buf;
    buf.write_string(collection);
    buf.write_u64(id);
    return buf.raw();
}

// Payload decoders
CreateCollectionPayload decode_create_collection(const std::vector<uint8_t>& payload) {
    ByteBuffer buf(payload);
    CreateCollectionPayload result;
    result.name = buf.read_string();
    result.dim = buf.read_u32();
    result.metric = static_cast<MetricType>(buf.read_u8());
    return result;
}

DropCollectionPayload decode_drop_collection(const std::vector<uint8_t>& payload) {
    ByteBuffer buf(payload);
    DropCollectionPayload result;
    result.name = buf.read_string();
    return result;
}

InsertVectorPayload decode_insert_vector(const std::vector<uint8_t>& payload) {
    ByteBuffer buf(payload);
    InsertVectorPayload result;
    result.collection = buf.read_string();
    result.id = buf.read_u64();
    Dimension dim = buf.read_u32();
    result.data.resize(dim);
    for (Dimension i = 0; i < dim; ++i) {
        result.data[i] = buf.read_float();
    }
    return result;
}

DeleteVectorPayload decode_delete_vector(const std::vector<uint8_t>& payload) {
    ByteBuffer buf(payload);
    DeleteVectorPayload result;
    result.collection = buf.read_string();
    result.id = buf.read_u64();
    return result;
}

} // namespace vdb
