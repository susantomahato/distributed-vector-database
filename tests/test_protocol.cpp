#include "core/protocol.h"
#include <cassert>
#include <iostream>
#include <variant>

int main() {
    // Test PING
    {
        auto cmd = vdb::parse_command("PING");
        assert(std::holds_alternative<vdb::PingCmd>(cmd));
    }

    // Test QUIT
    {
        auto cmd = vdb::parse_command("QUIT");
        assert(std::holds_alternative<vdb::QuitCmd>(cmd));
    }

    // Test CREATE COLLECTION
    {
        auto cmd = vdb::parse_command("CREATE COLLECTION test_col DIMENSION 128");
        assert(std::holds_alternative<vdb::CreateCollectionCmd>(cmd));
        auto& c = std::get<vdb::CreateCollectionCmd>(cmd);
        assert(c.name == "test_col");
        assert(c.dimension == 128);
        assert(c.metric == vdb::MetricType::L2);
    }

    // Test CREATE COLLECTION with METRIC
    {
        auto cmd = vdb::parse_command("CREATE COLLECTION embeddings DIMENSION 384 METRIC COSINE");
        assert(std::holds_alternative<vdb::CreateCollectionCmd>(cmd));
        auto& c = std::get<vdb::CreateCollectionCmd>(cmd);
        assert(c.name == "embeddings");
        assert(c.dimension == 384);
        assert(c.metric == vdb::MetricType::Cosine);
    }

    // Test INSERT
    {
        auto cmd = vdb::parse_command("INSERT INTO my_col VALUES [1.0, 2.0, 3.0]");
        assert(std::holds_alternative<vdb::InsertCmd>(cmd));
        auto& c = std::get<vdb::InsertCmd>(cmd);
        assert(c.collection == "my_col");
        assert(c.vec.dimension() == 3);
        assert(c.vec.data[0] == 1.0f);
        assert(c.vec.data[1] == 2.0f);
        assert(c.vec.data[2] == 3.0f);
    }

    // Test SEARCH
    {
        auto cmd = vdb::parse_command("SEARCH my_col [1.0, 2.0, 3.0] LIMIT 5");
        assert(std::holds_alternative<vdb::SearchCmd>(cmd));
        auto& c = std::get<vdb::SearchCmd>(cmd);
        assert(c.collection == "my_col");
        assert(c.query.dimension() == 3);
        assert(c.limit == 5);
    }

    // Test DROP COLLECTION
    {
        auto cmd = vdb::parse_command("DROP COLLECTION test_col");
        assert(std::holds_alternative<vdb::DropCollectionCmd>(cmd));
        auto& c = std::get<vdb::DropCollectionCmd>(cmd);
        assert(c.name == "test_col");
    }

    // Test SHOW COLLECTIONS
    {
        auto cmd = vdb::parse_command("SHOW COLLECTIONS");
        assert(std::holds_alternative<vdb::ShowCollectionsCmd>(cmd));
    }

    // Test DESCRIBE
    {
        auto cmd = vdb::parse_command("DESCRIBE my_col");
        assert(std::holds_alternative<vdb::DescribeCmd>(cmd));
        auto& c = std::get<vdb::DescribeCmd>(cmd);
        assert(c.name == "my_col");
    }

    // Test DELETE
    {
        auto cmd = vdb::parse_command("DELETE FROM my_col WHERE id=42");
        assert(std::holds_alternative<vdb::DeleteCmd>(cmd));
        auto& c = std::get<vdb::DeleteCmd>(cmd);
        assert(c.collection == "my_col");
        assert(c.id == 42);
    }

    // Test unknown command
    {
        auto cmd = vdb::parse_command("INVALID STUFF");
        assert(std::holds_alternative<vdb::UnknownCmd>(cmd));
    }

    // Test format functions
    {
        std::string ok = vdb::format_ok("test message");
        assert(ok == "+OK test message\n");

        std::string err = vdb::format_error("bad thing");
        assert(err == "-ERR bad thing\n");
    }

    std::cout << "All protocol tests passed!" << std::endl;
    return 0;
}
