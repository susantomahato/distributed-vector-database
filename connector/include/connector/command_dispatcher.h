#pragma once

#include "core/protocol.h"
#include <string>

namespace vdb {

class StorageEngine;

class CommandDispatcher {
public:
    explicit CommandDispatcher(StorageEngine& engine);

    std::string dispatch(const std::string& raw_command);

private:
    std::string handle_create(const CreateCollectionCmd& cmd);
    std::string handle_insert(const InsertCmd& cmd);
    std::string handle_search(const SearchCmd& cmd);
    std::string handle_drop(const DropCollectionCmd& cmd);
    std::string handle_show(const ShowCollectionsCmd& cmd);
    std::string handle_describe(const DescribeCmd& cmd);
    std::string handle_delete(const DeleteCmd& cmd);
    std::string handle_ping(const PingCmd& cmd);

    StorageEngine& engine_;
};

} // namespace vdb
