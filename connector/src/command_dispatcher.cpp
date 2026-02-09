#include "connector/command_dispatcher.h"
#include "storage/storage_engine.h"
#include <variant>

namespace vdb {

CommandDispatcher::CommandDispatcher(StorageEngine& engine)
    : engine_(engine) {}

std::string CommandDispatcher::dispatch(const std::string& raw_command) {
    Command cmd = parse_command(raw_command);

    return std::visit([this](auto&& arg) -> std::string {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, CreateCollectionCmd>)
            return handle_create(arg);
        else if constexpr (std::is_same_v<T, InsertCmd>)
            return handle_insert(arg);
        else if constexpr (std::is_same_v<T, SearchCmd>)
            return handle_search(arg);
        else if constexpr (std::is_same_v<T, DropCollectionCmd>)
            return handle_drop(arg);
        else if constexpr (std::is_same_v<T, ShowCollectionsCmd>)
            return handle_show(arg);
        else if constexpr (std::is_same_v<T, DescribeCmd>)
            return handle_describe(arg);
        else if constexpr (std::is_same_v<T, DeleteCmd>)
            return handle_delete(arg);
        else if constexpr (std::is_same_v<T, PingCmd>)
            return handle_ping(arg);
        else if constexpr (std::is_same_v<T, QuitCmd>)
            return format_ok("Bye");
        else if constexpr (std::is_same_v<T, UnknownCmd>)
            return format_error("Unknown command: " + arg.raw);
        else
            return format_error("Unhandled command");
    }, cmd);
}

std::string CommandDispatcher::handle_create(const CreateCollectionCmd& cmd) {
    Status status = engine_.create_collection(cmd.name, cmd.dimension, cmd.metric);
    if (!status.is_ok()) {
        return format_error(status.message());
    }
    return format_ok("Collection '" + cmd.name + "' created");
}

std::string CommandDispatcher::handle_insert(const InsertCmd& cmd) {
    VectorId id;
    Status status = engine_.insert_vector(cmd.collection, cmd.vec, id);
    if (!status.is_ok()) {
        return format_error(status.message());
    }
    return format_ok(std::to_string(id));
}

std::string CommandDispatcher::handle_search(const SearchCmd& cmd) {
    std::vector<SearchResult> results;
    Status status = engine_.search(cmd.collection, cmd.query, cmd.limit, results);
    if (!status.is_ok()) {
        return format_error(status.message());
    }
    return format_search_results(results);
}

std::string CommandDispatcher::handle_drop(const DropCollectionCmd& cmd) {
    Status status = engine_.drop_collection(cmd.name);
    if (!status.is_ok()) {
        return format_error(status.message());
    }
    return format_ok("Collection '" + cmd.name + "' dropped");
}

std::string CommandDispatcher::handle_show(const ShowCollectionsCmd& /*cmd*/) {
    auto infos = engine_.list_collections();
    return format_collection_list(infos);
}

std::string CommandDispatcher::handle_describe(const DescribeCmd& cmd) {
    CollectionInfo info;
    Status status = engine_.describe_collection(cmd.name, info);
    if (!status.is_ok()) {
        return format_error(status.message());
    }
    return format_collection_info(info);
}

std::string CommandDispatcher::handle_delete(const DeleteCmd& cmd) {
    Status status = engine_.delete_vector(cmd.collection, cmd.id);
    if (!status.is_ok()) {
        return format_error(status.message());
    }
    return format_ok("Deleted");
}

std::string CommandDispatcher::handle_ping(const PingCmd& /*cmd*/) {
    return format_ok("PONG");
}

} // namespace vdb
