#include "client/command_parser.h"
#include <algorithm>

namespace vdb {

bool validate_command(const std::string& input) {
    if (input.empty()) return false;

    std::string trimmed = input;
    // Remove leading/trailing whitespace
    size_t start = trimmed.find_first_not_of(" \t");
    if (start == std::string::npos) return false;
    size_t end = trimmed.find_last_not_of(" \t");
    trimmed = trimmed.substr(start, end - start + 1);

    // Get first word
    size_t space = trimmed.find(' ');
    std::string first = trimmed.substr(0, space);
    std::transform(first.begin(), first.end(), first.begin(), ::toupper);

    // Valid first keywords
    return first == "CREATE" || first == "DROP" || first == "INSERT" ||
           first == "SEARCH" || first == "DELETE" || first == "SHOW" ||
           first == "DESCRIBE" || first == "PING" || first == "QUIT" ||
           first == "EXIT" || first == "HELP";
}

} // namespace vdb
