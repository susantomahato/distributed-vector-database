#pragma once

#include <cstdint>
#include <string>

namespace vdb {

constexpr uint16_t DEFAULT_PORT = 7700;
constexpr const char* DEFAULT_HOST = "127.0.0.1";
constexpr const char* VERSION = "0.1.0";
constexpr size_t MAX_VECTOR_DIMENSION = 65536;
constexpr size_t MAX_COLLECTION_NAME_LENGTH = 256;
constexpr size_t MAX_LINE_LENGTH = 1048576; // 1MB

} // namespace vdb
