# myRedis

A Redis clone built from scratch in C++ — implementing the core feature set of Redis as it existed at launch in 2009.

<p align="center">
  <img src="https://img.shields.io/badge/language-C++-blue.svg" alt="Language">
  <img src="https://img.shields.io/badge/protocol-RESP-orange.svg" alt="Protocol">
  <img src="https://img.shields.io/badge/persistence-JSON-green.svg" alt="Persistence">
  <img src="https://img.shields.io/badge/concurrency-multithreaded-purple.svg" alt="Threading">
</p>

---

## Overview

myRedis is a fully functional in-memory key-value store that speaks the [RESP protocol](https://redis.io/docs/latest/develop/reference/protocol-spec/), making it compatible with the official `redis-cli` and `redis-benchmark` tools out of the box.

The goal is not to outperform official Redis, but to deeply understand how server applications, wire protocols, and in-memory data stores work from the ground up.

## Supported Commands

| Command | Description |
|---------|-------------|
| [SET](https://redis.io/docs/latest/commands/set/) | Set a key with optional expiry (EX, PX, EXAT, PXAT) |
| [GET](https://redis.io/docs/latest/commands/get/) | Retrieve a value by key |
| [EXISTS](https://redis.io/docs/latest/commands/exists/) | Check if one or more keys exist |
| [DEL](https://redis.io/docs/latest/commands/del/) | Delete one or more keys |
| [INCR](https://redis.io/docs/latest/commands/incr/) | Atomically increment an integer value |
| [DECR](https://redis.io/docs/latest/commands/decr/) | Atomically decrement an integer value |
| [LPUSH](https://redis.io/docs/latest/commands/lpush/) | Push elements to the head of a list |
| [RPUSH](https://redis.io/docs/latest/commands/rpush/) | Push elements to the tail of a list |
| [LRANGE](https://redis.io/docs/latest/commands/lrange/) | Get a range of elements from a list |
| [SAVE](https://redis.io/docs/latest/commands/save/) | Synchronously dump state to disk |

## Performance

Benchmarked using `redis-benchmark` with 100,000 requests:

`
# myRedis (port 2000)
redis-benchmark -p 2000 -t set,get, -n 100000 -q
SET: 207,468 requests/sec
GET: 213,675 requests/sec

# Official Redis (for comparison)
redis-benchmark -t set,get, -n 100000 -q
SET: 222,222 requests/sec
GET: 222,717 requests/sec
`

myRedis achieves **~95% of official Redis throughput** on basic GET/SET operations.

## Building

`ash
export REDIS_HOME=/path/to/your/clone
cd 
mkdir -p bin && cd bin
cmake 
make
`

This creates the `redis` executable in `/bin`.

## Running

`ash
cd 
bin/redis
`

Output on first run:
`
State restoral failed! Continuing with empty state...
Server listening on port: 2000
`

> **Note:** Run from `` — myRedis expects `config.json` in the working directory.

## Talking to myRedis

Use the official [redis-cli](https://redis.io/docs/latest/develop/connect/cli/):

`
$ redis-cli -p 2000
127.0.0.1:2000> ping
PONG
127.0.0.1:2000> set name "Manik"
OK
127.0.0.1:2000> get name
"Manik"
127.0.0.1:2000> rpush languages C++ Python Go
(integer) 3
127.0.0.1:2000> lrange languages 0 -1
1) "C++"
2) "Python"
3) "Go"
127.0.0.1:2000> save
OK
`

## Architecture

`
┌──────────────────────────────────────────────────────┐
│                    main() — server.cpp               │
│  Config loading → State restore → Snapshot thread    │
│              → TCP accept loop                       │
├──────────────────────────────────────────────────────┤
│            Thread-per-client model                   │
│  ┌─────────────┐  ┌─────────────┐  ┌──────────────┐ │
│  │ Client T1   │  │ Client T2   │  │ Client Tn    │ │
│  │ RESPParser  │  │ RESPParser  │  │ RESPParser   │ │
│  └──────┬──────┘  └──────┬──────┘  └──────┬───────┘ │
├─────────┴────────────────┴─────────────────┴────────┤
│              Command Dispatch (cmds.cpp)             │
│  ping │ echo │ set │ get │ exists │ del │ incr │ .. │
├──────────────────────────────────────────────────────┤
│           RedisStore (Singleton, Thread-safe)        │
│  ┌──────────────────┐  ┌───────────────────────┐    │
│  │ data (hash map)  │  │ list_data (hash map)  │    │
│  │ shared_mutex     │  │ shared_mutex          │    │
│  └──────────────────┘  └───────────────────────┘    │
├──────────────────────────────────────────────────────┤
│              Persistence Layer                       │
│  dump() → state.json    restore() ← state.json      │
└──────────────────────────────────────────────────────┘
`

## Design Decisions

| Decision | myRedis | Official Redis |
|----------|---------|----------------|
| **Threading** | Thread-per-client | Single-threaded event loop |
| **Concurrency** | `shared_mutex` (reader-writer locks) | No locking needed (single thread) |
| **Persistence** | JSON (`state.json`) | Binary RDB format |
| **Protocol** | RESP (compatible with redis-cli) | RESP |
| **Key Expiry** | Lazy deletion on access | Active + lazy deletion |

## Source Code Layout

| File | Purpose |
|------|---------|
| `server.cpp` | TCP server, accept loop, snapshot thread, request routing |
| `RESPParser.cpp/.h` | RESP protocol deserializer with 8KB read cache |
| `redisstore.cpp/.h` | Thread-safe singleton data store (hash maps + deques) |
| `cmds.cpp/.h` | Command implementations with input validation |
| `type.cpp/.h` | RESP type hierarchy for response serialization |
| `config.cpp/.h` | JSON config file reader |
| `config.json` | Server configuration (port, snapshot period) |
| `state.json` | Persisted in-memory state |

## Configuration

Edit `config.json`:
`json
{
    "port": 2000,
    "snapshot_period": 5
}
`

- `port`: TCP port for the server
- `snapshot_period`: Auto-save interval in minutes

## Future Improvements

- Connection pooling / thread pool instead of unbounded thread-per-client
- Binary persistence format (protobuf or RDB)
- Config passed as CLI arguments
- Pub/Sub support
- Explore specialized data structures (skip lists, zip lists)