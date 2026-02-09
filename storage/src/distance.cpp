#include "storage/distance.h"
#include <cmath>

namespace vdb {

float l2_distance(const float* a, const float* b, Dimension dim) {
    float sum = 0.0f;
    for (Dimension i = 0; i < dim; ++i) {
        float diff = a[i] - b[i];
        sum += diff * diff;
    }
    return sum;
}

float cosine_distance(const float* a, const float* b, Dimension dim) {
    float dot = 0.0f, norm_a = 0.0f, norm_b = 0.0f;
    for (Dimension i = 0; i < dim; ++i) {
        dot += a[i] * b[i];
        norm_a += a[i] * a[i];
        norm_b += b[i] * b[i];
    }
    float denom = std::sqrt(norm_a) * std::sqrt(norm_b);
    if (denom == 0.0f) return 1.0f;
    return 1.0f - (dot / denom);
}

float inner_product_distance(const float* a, const float* b, Dimension dim) {
    float dot = 0.0f;
    for (Dimension i = 0; i < dim; ++i) {
        dot += a[i] * b[i];
    }
    // Negate so that higher inner product = smaller distance
    return -dot;
}

DistanceFunc get_distance_func(MetricType metric) {
    switch (metric) {
        case MetricType::L2: return l2_distance;
        case MetricType::Cosine: return cosine_distance;
        case MetricType::InnerProduct: return inner_product_distance;
    }
    return l2_distance;
}

} // namespace vdb
