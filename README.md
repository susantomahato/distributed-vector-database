# Distributed Vector Database

A vector database written in C++ with HNSW-based approximate nearest neighbor search, a TCP server with connector and storage modules, and a `vsql` CLI client.

## Architecture

```
core/          - Shared types, protocol, serialization
storage/       - Storage engine, collections, HNSW index, WAL
connector/     - TCP listener, sessions, command dispatcher
server/        - vdb-server entry point
client/        - vsql CLI client
tests/         - Unit tests
```

## Building

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

Produces two binaries:
- `build/server/vdb-server` - the database server
- `build/client/vsql` - the CLI client

## Running

Start the server:

```bash
./build/server/vdb-server --host 127.0.0.1 --port 7700 --data ./vdb_data
```

Connect with the client:

```bash
./build/client/vsql --host 127.0.0.1 --port 7700
```

## VSQL Commands

```sql
CREATE COLLECTION <name> DIMENSION <dim> [METRIC <L2|COSINE|IP>]
INSERT INTO <collection> VALUES [v1, v2, ...]
SEARCH <collection> [v1, v2, ...] LIMIT <k>
DELETE FROM <collection> WHERE id=<id>
DROP COLLECTION <name>
SHOW COLLECTIONS
DESCRIBE <name>
PING
QUIT
```

## Testing

```bash
cd build
ctest --output-on-failure
```

## Requirements

- C++17 compiler (GCC 8+ or Clang 7+)
- CMake 3.16+
- POSIX (Linux/macOS)
- No external dependencies
