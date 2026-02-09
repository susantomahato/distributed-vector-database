#include "core/protocol.h"
#include <algorithm>
#include <sstream>

namespace vdb {

namespace {

std::string to_upper(const std::string& s) {
    std::string result = s;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Parse a vector literal like [1.0, 2.0, 3.0]
bool parse_vector_literal(const std::string& s, Vector& out) {
    std::string trimmed = trim(s);
    if (trimmed.empty() || trimmed.front() != '[' || trimmed.back() != ']')
        return false;

    std::string inner = trimmed.substr(1, trimmed.size() - 2);
    std::istringstream iss(inner);
    std::string token;
    out.data.clear();

    while (std::getline(iss, token, ',')) {
        token = trim(token);
        if (token.empty()) continue;
        try {
            out.data.push_back(std::stof(token));
        } catch (...) {
            return false;
        }
    }
    return !out.data.empty();
}

} // anonymous namespace

Command parse_command(const std::string& line) {
    std::string trimmed = trim(line);
    if (trimmed.empty()) return UnknownCmd{line};

    std::istringstream iss(trimmed);
    std::string first_word;
    iss >> first_word;
    std::string upper_first = to_upper(first_word);

    // PING
    if (upper_first == "PING") {
        return PingCmd{};
    }

    // QUIT
    if (upper_first == "QUIT" || upper_first == "EXIT") {
        return QuitCmd{};
    }

    // SHOW COLLECTIONS
    if (upper_first == "SHOW") {
        std::string second;
        iss >> second;
        if (to_upper(second) == "COLLECTIONS") {
            return ShowCollectionsCmd{};
        }
        return UnknownCmd{line};
    }

    // DESCRIBE <name>
    if (upper_first == "DESCRIBE") {
        std::string name;
        iss >> name;
        if (name.empty()) return UnknownCmd{line};
        return DescribeCmd{name};
    }

    // CREATE COLLECTION <name> DIMENSION <dim> [METRIC <metric>]
    if (upper_first == "CREATE") {
        std::string second;
        iss >> second;
        if (to_upper(second) != "COLLECTION") return UnknownCmd{line};

        std::string name;
        iss >> name;
        if (name.empty()) return UnknownCmd{line};

        CreateCollectionCmd cmd;
        cmd.name = name;
        cmd.metric = MetricType::L2;

        std::string token;
        while (iss >> token) {
            std::string upper_token = to_upper(token);
            if (upper_token == "DIMENSION" || upper_token == "DIM") {
                uint32_t dim;
                if (!(iss >> dim)) return UnknownCmd{line};
                cmd.dimension = dim;
            } else if (upper_token == "METRIC") {
                std::string metric_str;
                if (!(iss >> metric_str)) return UnknownCmd{line};
                cmd.metric = string_to_metric(metric_str);
            }
        }
        if (cmd.dimension == 0) return UnknownCmd{line};
        return cmd;
    }

    // DROP COLLECTION <name>
    if (upper_first == "DROP") {
        std::string second;
        iss >> second;
        if (to_upper(second) != "COLLECTION") return UnknownCmd{line};
        std::string name;
        iss >> name;
        if (name.empty()) return UnknownCmd{line};
        return DropCollectionCmd{name};
    }

    // INSERT INTO <collection> VALUES [v1, v2, ...]
    if (upper_first == "INSERT") {
        std::string into;
        iss >> into;
        if (to_upper(into) != "INTO") return UnknownCmd{line};

        std::string collection;
        iss >> collection;
        if (collection.empty()) return UnknownCmd{line};

        std::string values_kw;
        iss >> values_kw;
        if (to_upper(values_kw) != "VALUES") return UnknownCmd{line};

        // Find the vector literal in the remaining string
        size_t current_pos = static_cast<size_t>(iss.tellg());
        if (current_pos == std::string::npos) return UnknownCmd{line};

        std::string remaining = trimmed.substr(current_pos);
        Vector vec;
        if (!parse_vector_literal(trim(remaining), vec)) return UnknownCmd{line};

        InsertCmd cmd;
        cmd.collection = collection;
        cmd.vec = std::move(vec);
        return cmd;
    }

    // SEARCH <collection> [query_vector] LIMIT <k>
    if (upper_first == "SEARCH") {
        std::string collection;
        iss >> collection;
        if (collection.empty()) return UnknownCmd{line};

        // Find the vector literal
        size_t vec_start = trimmed.find('[');
        size_t vec_end = trimmed.find(']');
        if (vec_start == std::string::npos || vec_end == std::string::npos)
            return UnknownCmd{line};

        std::string vec_str = trimmed.substr(vec_start, vec_end - vec_start + 1);
        Vector query;
        if (!parse_vector_literal(vec_str, query)) return UnknownCmd{line};

        // Parse LIMIT
        uint32_t limit = 10; // default
        std::string after_vec = trimmed.substr(vec_end + 1);
        std::istringstream after_iss(after_vec);
        std::string token;
        while (after_iss >> token) {
            if (to_upper(token) == "LIMIT") {
                if (!(after_iss >> limit)) limit = 10;
            }
        }

        SearchCmd cmd;
        cmd.collection = collection;
        cmd.query = std::move(query);
        cmd.limit = limit;
        return cmd;
    }

    // DELETE FROM <collection> WHERE id=<id>
    if (upper_first == "DELETE") {
        std::string from;
        iss >> from;
        if (to_upper(from) != "FROM") return UnknownCmd{line};

        std::string collection;
        iss >> collection;

        std::string where;
        iss >> where;
        if (to_upper(where) != "WHERE") return UnknownCmd{line};

        std::string id_expr;
        iss >> id_expr;

        // Parse id=<number>
        size_t eq_pos = id_expr.find('=');
        if (eq_pos == std::string::npos) return UnknownCmd{line};

        std::string key = to_upper(id_expr.substr(0, eq_pos));
        if (key != "ID") return UnknownCmd{line};

        try {
            VectorId id = std::stoull(id_expr.substr(eq_pos + 1));
            DeleteCmd cmd;
            cmd.collection = collection;
            cmd.id = id;
            return cmd;
        } catch (...) {
            return UnknownCmd{line};
        }
    }

    return UnknownCmd{line};
}

std::string format_ok(const std::string& message) {
    return "+OK " + message + "\n";
}

std::string format_error(const std::string& message) {
    return "-ERR " + message + "\n";
}

std::string format_search_results(const std::vector<SearchResult>& results) {
    std::string response = "+OK " + std::to_string(results.size()) + "\n";
    for (const auto& r : results) {
        response += std::to_string(r.id) + " " + std::to_string(r.distance) + "\n";
    }
    return response;
}

std::string format_collection_list(const std::vector<CollectionInfo>& infos) {
    std::string response = "+OK " + std::to_string(infos.size()) + "\n";
    for (const auto& info : infos) {
        response += info.name
            + " dim=" + std::to_string(info.dimension)
            + " metric=" + metric_to_string(info.metric)
            + " count=" + std::to_string(info.vector_count) + "\n";
    }
    return response;
}

std::string format_collection_info(const CollectionInfo& info) {
    return "+OK name=" + info.name
        + " dim=" + std::to_string(info.dimension)
        + " metric=" + metric_to_string(info.metric)
        + " count=" + std::to_string(info.vector_count)
        + " index_size=" + std::to_string(info.index_size) + "\n";
}

} // namespace vdb
