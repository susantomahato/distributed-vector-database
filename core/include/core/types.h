#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vdb {

using VectorId = uint64_t;
using Dimension = uint32_t;

struct Vector {
    std::vector<float> data;

    Dimension dimension() const { return static_cast<Dimension>(data.size()); }
    bool empty() const { return data.empty(); }
};

enum class MetricType : uint8_t {
    L2 = 0,
    Cosine = 1,
    InnerProduct = 2,
};

struct CollectionSchema {
    std::string name;
    Dimension dimension;
    MetricType metric;
};

struct VectorRecord {
    VectorId id;
    Vector vec;
};

struct SearchResult {
    VectorId id;
    float distance;
};

struct CollectionInfo {
    std::string name;
    Dimension dimension;
    MetricType metric;
    uint64_t vector_count;
    size_t index_size;
};

std::string metric_to_string(MetricType m);
MetricType string_to_metric(const std::string& s);

} // namespace vdb
