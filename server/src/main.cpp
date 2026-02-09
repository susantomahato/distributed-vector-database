#include "core/constants.h"
#include "server/server.h"
#include <csignal>
#include <cstring>
#include <iostream>
#include <string>

static vdb::Server* g_server = nullptr;

static void signal_handler(int sig) {
    std::cout << "\nReceived signal " << sig << ", shutting down..." << std::endl;
    if (g_server) {
        g_server->stop();
    }
    std::exit(0);
}

static void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "Options:\n"
              << "  --host <addr>    Listen address (default: " << vdb::DEFAULT_HOST << ")\n"
              << "  --port <port>    Listen port (default: " << vdb::DEFAULT_PORT << ")\n"
              << "  --data <dir>     Data directory (default: ./vdb_data)\n"
              << "  --help           Show this help\n";
}

int main(int argc, char* argv[]) {
    vdb::ServerConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--host" && i + 1 < argc) {
            config.host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            config.port = static_cast<uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--data" && i + 1 < argc) {
            config.data_directory = argv[++i];
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }

    // Set up signal handlers
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    vdb::Server server(config);
    g_server = &server;

    if (!server.start()) {
        std::cerr << "Failed to start server" << std::endl;
        return 1;
    }

    return 0;
}
