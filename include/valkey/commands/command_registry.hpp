#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "valkey/commands/icommand.hpp"
#include "valkey/commands/string_commands.hpp"
#include "valkey/commands/list_commands.hpp"
#include "valkey/commands/set_commands.hpp"
#include "valkey/commands/geo_commands.hpp"
#include "valkey/commands/common_commands.hpp"


class CommandRegistry {
public:
template <typename DB>
CommandRegistry(DB& db) {
  Register<GetCommand>("GET", db);
  Register<SetCommand>("SET", db);
  Register<StrlenCommand>("STRLEN", db);
  Register<AppendCommand>("APPEND", db);

  Register<RPushCommand>("RPUSH", db);
  Register<LPushCommand>("LPUSH", db);
  Register<RPopCommand>("RPOP", db);
  Register<LPopCommand>("LPOP", db);
  Register<LlenCommand>("LLEN", db);
  Register<LRangeCommand>("LRANGE", db);
  Register<LIndexCommand>("LINDEX", db);
  Register<LSetCommand>("LSET", db);
  Register<LInsertCommand>("LINSERT", db);

  Register<SAddCommand>("SADD", db);
  Register<SRemCommand>("SREM", db);
  Register<SisMemberCommand>("SISMEMBER", db);
  Register<SMembersCommand>("SMEMBERS", db);
  Register<ScardCommand>("SCARD", db);
  Register<SUnionCommand>("SUNION", db);
  Register<SInterCommand>("SINTER", db);
  Register<SDiffCommand>("SDIFF", db);
  Register<SMoveCommand>("SMOVE", db);

  Register<GeoAddCommand>("GEOADD", db);
  Register<GeoPosCommand>("GEOPOS", db);
  Register<GeoDistCommand>("GEODIST", db);
  Register<GeoSearchCommand>("GEOSEARCH", db);
  Register<GeoSearchStoreCommand>("GEOSEARCHSTORE", db);

  Register<TypeCommand>("TYPE", db);
  Register<ExpireCommand>("EXPIRE", db);
  Register<TtlCommand>("TTL", db);
  Register<DelCommand>("DEL", db);
  Register<ExistsCommand>("EXISTS", db);
  Register<KeysCommand>("KEYS", db);
  Register<FlushDbCommand>("FLUSHDB", db);
  Register<DbSizeCommand>("DBSIZE", db);
  Register<MemoryCommand>("MEMORY", db);
  Register<ConfigCommand>("CONFIG", db);

}

  Result DetectCommand(Command& command) {
    auto it = commands_.find(command.com);

    if (it == commands_.end()) { return {true, "(error) unknown command '" + command.com + "'"}; }

    return it->second->Execute(command);

  }
private:
  std::unordered_map<std::string, std::unique_ptr<ICommand>> commands_;

  template <typename CommandT, typename DB>
  void Register(const std::string& name, DB& db) {
  using NeedDb = typename CommandT::DatabaseType;

  commands_[name] = std::make_unique<CommandT>(
      static_cast<NeedDb&>(db)
  );
}
};