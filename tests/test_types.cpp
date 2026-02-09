#include "core/types.h"
#include <cassert>
#include <iostream>

int main() {
    // Test Vector
    vdb::Vector v;
    v.data = {1.0f, 2.0f, 3.0f};
    assert(v.dimension() == 3);
    assert(!v.empty());

    vdb::Vector empty_vec;
    assert(empty_vec.empty());
    assert(empty_vec.dimension() == 0);

    // Test MetricType conversion
    assert(vdb::metric_to_string(vdb::MetricType::L2) == "L2");
    assert(vdb::metric_to_string(vdb::MetricType::Cosine) == "COSINE");
    assert(vdb::metric_to_string(vdb::MetricType::InnerProduct) == "IP");

    assert(vdb::string_to_metric("L2") == vdb::MetricType::L2);
    assert(vdb::string_to_metric("cosine") == vdb::MetricType::Cosine);
    assert(vdb::string_to_metric("IP") == vdb::MetricType::InnerProduct);

    // Test SearchResult
    vdb::SearchResult r{42, 1.5f};
    assert(r.id == 42);
    assert(r.distance == 1.5f);

    std::cout << "All type tests passed!" << std::endl;
    return 0;
}
