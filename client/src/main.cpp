#include "client/command_parser.h"
#include "client/result_formatter.h"
#include "client/vsql_client.h"
#include "core/constants.h"
#include <algorithm>
#include <iostream>
#include <string>

static void print_help() {
    std::cout << "\nAvailable commands:\n"
              << "  CREATE COLLECTION <name> DIMENSION <dim> [METRIC <L2|COSINE|IP>]\n"
              << "  DROP COLLECTION <name>\n"
              << "  SHOW COLLECTIONS\n"
              << "  DESCRIBE <name>\n"
              << "  INSERT INTO <collection> VALUES [v1, v2, ...]\n"
              << "  SEARCH <collection> [v1, v2, ...] LIMIT <k>\n"
              << "  DELETE FROM <collection> WHERE id=<id>\n"
              << "  PING\n"
              << "  QUIT / EXIT\n"
              << "  HELP\n\n";
}

static void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "Options:\n"
              << "  --host <addr>    Server address (default: " << vdb::DEFAULT_HOST << ")\n"
              << "  --port <port>    Server port (default: " << vdb::DEFAULT_PORT << ")\n"
              << "  --help           Show this help\n";
}

int main(int argc, char* argv[]) {
    std::string host = vdb::DEFAULT_HOST;
    uint16_t port = vdb::DEFAULT_PORT;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<uint16_t>(std::stoi(argv[++i]));
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }

    vdb::VsqlClient client(host, port);

    std::cout << "vsql - Vector Database CLI v" << vdb::VERSION << "\n";
    std::cout << "Connecting to " << host << ":" << port << "...\n";

    if (!client.connect()) {
        std::cerr << "Failed to connect to " << host << ":" << port << "\n";
        std::cerr << "Is the server running?\n";
        return 1;
    }

    std::cout << "Connected.\n";
    std::cout << "Type 'help' for usage, 'quit' to exit.\n\n";

    std::string line;
    while (true) {
        std::cout << "vsql> " << std::flush;
        if (!std::getline(std::cin, line)) break;

        // Trim whitespace
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        size_t end = line.find_last_not_of(" \t");
        line = line.substr(start, end - start + 1);

        if (line.empty()) continue;

        // Local help command
        std::string upper_line = line;
        std::transform(upper_line.begin(), upper_line.end(), upper_line.begin(), ::toupper);
        if (upper_line == "HELP") {
            print_help();
            continue;
        }

        // Send to server
        std::string response = client.execute(line);
        std::cout << vdb::colorize_response(response) << "\n";

        // Exit on quit
        if (upper_line == "QUIT" || upper_line == "EXIT") {
            break;
        }
    }

    client.disconnect();
    std::cout << "Disconnected.\n";
    return 0;
}
