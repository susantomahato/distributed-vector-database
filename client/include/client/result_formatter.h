#pragma once

#include <string>
#include <vector>

namespace vdb {

std::string format_result_table(const std::string& response,
                                const std::vector<std::string>& extra_lines);
std::string colorize_response(const std::string& response);

} // namespace vdb
