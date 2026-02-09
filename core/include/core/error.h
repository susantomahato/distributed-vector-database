#pragma once

#include <string>

namespace vdb {

enum class ErrorCode {
    OK = 0,
    COLLECTION_NOT_FOUND,
    COLLECTION_ALREADY_EXISTS,
    DIMENSION_MISMATCH,
    INVALID_VECTOR,
    INVALID_COMMAND,
    VECTOR_NOT_FOUND,
    IO_ERROR,
    INTERNAL_ERROR,
};

class Status {
public:
    Status() : code_(ErrorCode::OK) {}
    Status(ErrorCode code, const std::string& message = "")
        : code_(code), message_(message) {}

    static Status ok() { return Status(); }
    static Status error(ErrorCode code, const std::string& msg) {
        return Status(code, msg);
    }

    bool is_ok() const { return code_ == ErrorCode::OK; }
    ErrorCode code() const { return code_; }
    const std::string& message() const { return message_; }

private:
    ErrorCode code_;
    std::string message_;
};

} // namespace vdb
