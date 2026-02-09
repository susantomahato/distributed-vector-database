#include "core/types.h"
#include <algorithm>

namespace vdb {

std::string metric_to_string(MetricType m) {
    switch (m) {
        case MetricType::L2: return "L2";
        case MetricType::Cosine: return "COSINE";
        case MetricType::InnerProduct: return "IP";
    }
    return "UNKNOWN";
}

MetricType string_to_metric(const std::string& s) {
    std::string upper = s;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    if (upper == "L2") return MetricType::L2;
    if (upper == "COSINE") return MetricType::Cosine;
    if (upper == "IP" || upper == "INNER_PRODUCT" || upper == "INNERPRODUCT")
        return MetricType::InnerProduct;
    return MetricType::L2;
}

} // namespace vdb
