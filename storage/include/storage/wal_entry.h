#pragma once

#include "core/types.h"
#include <cstdint>
#include <string>
#include <vector>

namespace vdb {

enum class WalOpType : uint8_t {
    CREATE_COLLECTION = 1,
    DROP_COLLECTION = 2,
    INSERT_VECTOR = 3,
    DELETE_VECTOR = 4,
};

struct WalEntry {
    uint32_t crc;
    uint32_t length;
    WalOpType op_type;
    uint64_t sequence_number;
    std::vector<uint8_t> payload;

    std::vector<uint8_t> serialize() const;
    static size_t deserialize(const uint8_t* data, size_t available, WalEntry& out);
};

// CRC32 utility
uint32_t crc32(const uint8_t* data, size_t length);

// Payload encoders
std::vector<uint8_t> encode_create_collection_payload(
    const std::string& name, Dimension dim, MetricType metric);

std::vector<uint8_t> encode_drop_collection_payload(const std::string& name);

std::vector<uint8_t> encode_insert_vector_payload(
    const std::string& collection, VectorId id, const float* data, Dimension dim);

std::vector<uint8_t> encode_delete_vector_payload(
    const std::string& collection, VectorId id);

// Payload decoders
struct CreateCollectionPayload { std::string name; Dimension dim; MetricType metric; };
struct DropCollectionPayload { std::string name; };
struct InsertVectorPayload { std::string collection; VectorId id; std::vector<float> data; };
struct DeleteVectorPayload { std::string collection; VectorId id; };

CreateCollectionPayload decode_create_collection(const std::vector<uint8_t>& payload);
DropCollectionPayload decode_drop_collection(const std::vector<uint8_t>& payload);
InsertVectorPayload decode_insert_vector(const std::vector<uint8_t>& payload);
DeleteVectorPayload decode_delete_vector(const std::vector<uint8_t>& payload);

} // namespace vdb
