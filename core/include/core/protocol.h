#pragma once

#include "core/types.h"
#include <string>
#include <variant>
#include <vector>

namespace vdb {

enum class CommandType : uint8_t {
    CREATE_COLLECTION,
    INSERT,
    SEARCH,
    DROP_COLLECTION,
    SHOW_COLLECTIONS,
    DESCRIBE,
    DELETE,
    PING,
    QUIT,
    UNKNOWN,
};

struct CreateCollectionCmd {
    std::string name;
    Dimension dimension;
    MetricType metric = MetricType::L2;
};

struct InsertCmd {
    std::string collection;
    Vector vec;
};

struct SearchCmd {
    std::string collection;
    Vector query;
    uint32_t limit;
};

struct DropCollectionCmd { std::string name; };
struct ShowCollectionsCmd {};
struct DescribeCmd { std::string name; };
struct DeleteCmd { std::string collection; VectorId id; };
struct PingCmd {};
struct QuitCmd {};
struct UnknownCmd { std::string raw; };

using Command = std::variant<
    CreateCollectionCmd, InsertCmd, SearchCmd,
    DropCollectionCmd, ShowCollectionsCmd, DescribeCmd,
    DeleteCmd, PingCmd, QuitCmd, UnknownCmd
>;

Command parse_command(const std::string& line);

std::string format_ok(const std::string& message);
std::string format_error(const std::string& message);
std::string format_search_results(const std::vector<SearchResult>& results);
std::string format_collection_list(const std::vector<CollectionInfo>& infos);
std::string format_collection_info(const CollectionInfo& info);

} // namespace vdb
