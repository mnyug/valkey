# valkey

A Redis/Valkey-compatible in-memory key-value store implemented in C++20.

Supports String, List, Set, and Geospatial data types with a subset of the [Valkey command set](https://valkey.io/commands/). Reads commands from stdin line by line, writes results to stdout — works as a REPL or can be driven via pipes.

---

## Features

- **4 data types:** String, List, Set, Geo
- **35+ commands** with Redis-compatible output format
- **TTL / lazy expiration** via `EXPIRE` + `TTL`, keys are purged on access
- **Memory limit** via `--maxmemory` CLI flag or `CONFIG SET maxmemory` at runtime (supports `b/kb/mb/gb` suffixes)
- **OOM protection** — write commands return an error when the memory limit is exceeded
- **Geo radius search** with Haversine distance, unit conversion (m/km/mi/ft), sorting and count limiting
- **Type safety** — operations on wrong key types return `(error) wrongtype`
- **Full test suite** via GoogleTest covering all store types

---

## Architecture

```
bin/
  main.cpp                  entry point: CLI args, REPL loop, error handling

include/valkey/
  core/
    command.hpp             Command struct { com, args }
    result.hpp              Result type { is_error, message }
    lexer.hpp               tokenizer — splits input line, uppercases command name
    parse.hpp               helpers: ParseInt, ParseUInt, ParseDouble

  database/
    storage.hpp             Storage: shared hashmap + TTL expiry map
    value.hpp               Value = variant<StringValue, ListValue, SetValue, GeoValue>
    interfaces.hpp          5 pure-virtual interfaces: IStringDatabase, IListDatabase,
                            ISetDatabase, IGeoDatabase, ICommonDatabase
    database.hpp            DataBase: implements all 5 interfaces, delegates to stores
    StringStore.hpp         GET, SET, STRLEN, APPEND
    ListStore.hpp           LPUSH/RPUSH, LPOP/RPOP, LLEN, LRANGE, LINDEX, LSET, LINSERT
    SetStore.hpp            SADD, SREM, SISMEMBER, SMEMBERS, SCARD, SUNION, SINTER, SDIFF, SMOVE
    GeoStore.hpp            GEOADD, GEOPOS, GEODIST, GEOSEARCH, GEOSEARCHSTORE
    CommonStore.hpp         TYPE, DEL, EXISTS, KEYS, FLUSHDB, DBSIZE, MEMORY, CONFIG, EXPIRE, TTL

  commands/
    icommand.hpp            ICommand interface: Execute(Command) -> Result
    string_commands.hpp     command classes for String type
    list_commands.hpp       command classes for List type
    set_commands.hpp        command classes for Set type
    geo_commands.hpp        command classes for Geo type (base class + specializations)
    common_commands.hpp     command classes for cross-type operations
    command_registry.hpp    CommandRegistry: maps command name -> ICommand instance
                            uses template registration to statically bind command to its store type

tests/
  test_string_store.cpp
  test_list_store.cpp
  test_set_store.cpp
  test_geo_store.cpp
  test_common_store.cpp
```

### Key design decisions

**Interface segregation.** Each data type has its own pure-virtual interface. `DataBase` implements all five and delegates to dedicated store classes that share a single `Storage` instance. This keeps each store focused and independently testable.

**Command pattern.** Every command is a class inheriting from `ICommand`. Type-specific base classes (e.g. `GeoCommand`) handle common argument validation and type checking before dispatching to `ExecuteImpl`. `CommandRegistry` registers commands at startup using a template helper that casts `DataBase` to the required interface — no runtime downcasting needed later.

**Shared storage, isolated logic.** All stores operate on the same `Storage` struct (a single `unordered_map<string, Value>` and an expiry map). Stores don't know about each other — cross-type operations like `DEL`, `TYPE`, `EXISTS` live in `CommonStore`.

**Lazy TTL expiration.** `Storage::PurgeIfExpired` is called on every key access. `PurgeAllExpired` is available for bulk cleanup (e.g. on `KEYS`).

---

## Build

Requirements: CMake 3.20+, C++20 compiler (GCC 12+ or Clang 14+)

```bash
cmake -S . -B build
cmake --build build
```

Run tests:

```bash
cd build && ctest --output-on-failure
```

---

## Usage

```bash
./build/labwork10 [--maxmemory <value>]
```

Examples:

```bash
./build/labwork10
./build/labwork10 --maxmemory 64mb
./build/labwork10 --maxmemory 512kb
```

Input is read from stdin. Each line is one command. Output goes to stdout, errors to stderr. Send `EXIT` or EOF to quit.

```
> SET city Moscow
OK
> GET city
Moscow
> EXPIRE city 10
1
> TTL city
10
> LPUSH queue task1 task2 task3
3
> LRANGE queue 0 -1
task3
task2
task1
> GEOADD locations 37.6173 55.7558 Moscow 30.3141 59.9386 Petersburg
2
> GEODIST locations Moscow Petersburg km
634.894...
> GEOSEARCH locations FROMLONLAT 37.6 55.7 BYRADIUS 100 km ASC
Moscow
```

---

## Implemented commands

| Type    | Commands |
|---------|----------|
| String  | `GET` `SET` `STRLEN` `APPEND` |
| List    | `LPUSH` `RPUSH` `LPOP` `RPOP` `LLEN` `LRANGE` `LINDEX` `LSET` `LINSERT` |
| Set     | `SADD` `SREM` `SISMEMBER` `SMEMBERS` `SCARD` `SUNION` `SINTER` `SDIFF` `SMOVE` |
| Geo     | `GEOADD` `GEOPOS` `GEODIST` `GEOSEARCH` `GEOSEARCHSTORE` |
| Common  | `TYPE` `DEL` `EXISTS` `KEYS` `FLUSHDB` `DBSIZE` `EXPIRE` `TTL` `MEMORY USAGE` `CONFIG GET/SET` |

---

## What's missing / roadmap

**Commands not yet implemented:**

- String: `INCR`, `INCRBY`, `DECR`, `DECRBY`, `MGET`, `MSET`, `SETNX`, `GETDEL`, `GETSET`
- List: `LPUSHX`, `RPUSHX`, `LMOVE`, `LPOS`, `LREM`
- Set: `SMISMEMBER`, `SRANDMEMBER`, `SPOP`
- Sorted set type (`ZADD`, `ZRANGE`, `ZRANK`, `ZSCORE`, `ZREM`, ...)
- Hash type (`HSET`, `HGET`, `HMSET`, `HGETALL`, `HDEL`, ...)

**Features not implemented:**

- Network layer — currently stdin/stdout only, no TCP/RESP protocol
- Persistence — no RDB snapshots or AOF logging, all data is lost on exit
- Pub/Sub (`SUBSCRIBE`, `PUBLISH`, `UNSUBSCRIBE`)
- Transactions (`MULTI`, `EXEC`, `DISCARD`, `WATCH`)
- Authentication (`AUTH`, `ACL`)
- Replication and clustering
- Lua scripting (`EVAL`)
- `OBJECT ENCODING` — all types use a single in-memory representation, no adaptive encoding
- Pattern matching in `KEYS` is basic — does not fully replicate Redis glob semantics
