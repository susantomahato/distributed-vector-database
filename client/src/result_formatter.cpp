#include "client/result_formatter.h"
#include <cstdlib>
#include <sstream>

namespace vdb {

std::string format_result_table(const std::string& /*response*/,
                                const std::vector<std::string>& extra_lines) {
    std::string result;

    // Format extra lines (search results, collection lists) as a table
    if (!extra_lines.empty()) {
        for (const auto& line : extra_lines) {
            result += "  " + line + "\n";
        }
    }

    return result;
}

std::string colorize_response(const std::string& response) {
    // Check if terminal supports colors
    const char* term = std::getenv("TERM");
    bool use_color = term && std::string(term) != "dumb";

    if (!use_color) return response;

    std::string result;
    std::istringstream iss(response);
    std::string line;

    while (std::getline(iss, line)) {
        if (line.substr(0, 3) == "+OK") {
            // Green for success
            result += "\033[32m" + line + "\033[0m\n";
        } else if (line.substr(0, 4) == "-ERR") {
            // Red for errors
            result += "\033[31m" + line + "\033[0m\n";
        } else {
            result += line + "\n";
        }
    }

    // Remove trailing newline
    if (!result.empty() && result.back() == '\n') {
        result.pop_back();
    }

    return result;
}

} // namespace vdb
