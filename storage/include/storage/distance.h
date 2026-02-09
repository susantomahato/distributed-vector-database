#pragma once

#include "core/types.h"
#include <functional>

namespace vdb {

using DistanceFunc = std::function<float(const float*, const float*, Dimension)>;

float l2_distance(const float* a, const float* b, Dimension dim);
float cosine_distance(const float* a, const float* b, Dimension dim);
float inner_product_distance(const float* a, const float* b, Dimension dim);

DistanceFunc get_distance_func(MetricType metric);

} // namespace vdb
