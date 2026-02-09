#include "storage/hnsw_node.h"

namespace vdb {

HnswNode::HnswNode(VectorId id, int max_level)
    : id_(id), max_level_(max_level), neighbors_(max_level + 1) {}

} // namespace vdb
