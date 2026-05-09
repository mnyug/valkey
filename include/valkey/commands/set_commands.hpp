#pragma once

#include <cstddef>

#include "valkey/commands/icommand.hpp"
#include "valkey/database/interfaces.hpp"

class SetBaseCommand: public ICommand {
public:
  SetBaseCommand(ISetDatabase& db, size_t min_args_count)
      : db_(db), min_args_count_(min_args_count) {}

  Result Execute(const Command& command) override {
    if (command.args.size() < min_args_count_) { return Result(true, "(error) wrong number of arguments"); } 
    else if (auto err = CheckType(command.args[0]) ) { return *err; }

    return ExecuteImpl(command);
  }
protected:
  ISetDatabase& db_;

  std::vector<std::string> GetValues(const Command& command) {
    std::vector<std::string> values;

    for (size_t i = 1; i < command.args.size(); ++i) { values.push_back(command.args[i]); }

    return values;
  }

  std::optional<Result> CheckOom() {
    if (db_.ExceedsLimit()) { return Result(true, "(error) OOM command not allowed when used memory > 'maxmemory'"); }
    return std::nullopt;
  }

  std::optional<Result> CheckType(const std::string& key) {
    if (db_.Exists(key) && !db_.IsSet(key)) { return Result(true, "(error) wrongtype"); }
    return std::nullopt;
  }

private:
  size_t min_args_count_;

  virtual Result ExecuteImpl(const Command& command) = 0;

};

class SAddCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SAddCommand(ISetDatabase& db) : SetBaseCommand(db, 2) {}

  Result ExecuteImpl(const Command& command) override {
    if (auto err = CheckOom()) { return *err; }
    return Result(false, db_.SAdd(command.args[0], GetValues(command)));
  }
};

class SRemCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SRemCommand(ISetDatabase& db) : SetBaseCommand(db, 2) {}

  Result ExecuteImpl(const Command& command) override { 
  std::string key = command.args[0];
  std::vector<std::string> values = GetValues(command);

  return Result( false, db_.SRem(key, values) );
  }
};

class SisMemberCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SisMemberCommand(ISetDatabase& db) : SetBaseCommand(db, 2) {}
private:
  Result ExecuteImpl(const Command& command) override { 
  std::string key = command.args[0];
  std::string value = command.args[1];

  return Result( false, db_.SisMember(key, value) );
  }
};

class SMembersCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SMembersCommand(ISetDatabase& db) : SetBaseCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override { 
    std::string key = command.args[0];

    return Result( false, db_.SMembers(key) );
  }
};


class ScardCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  ScardCommand(ISetDatabase& db) : SetBaseCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override { 
    std::string key = command.args[0];

    return Result( false, db_.Scard(key) );
  }
};

class SUnionCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SUnionCommand(ISetDatabase& db) : SetBaseCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override { 
    std::string key = command.args[0];
    std::vector<std::string> keys = GetValues(command);

    return Result( false, db_.SUnion(key, keys) );
  }
};

class SInterCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SInterCommand(ISetDatabase& db) : SetBaseCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override { 
    std::string key = command.args[0];
    std::vector<std::string> keys = GetValues(command);

    return Result( false, db_.SInter(key, keys) );
  }
};

class SDiffCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SDiffCommand(ISetDatabase& db) : SetBaseCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override { 
    std::string key = command.args[0];
    std::vector<std::string> keys = GetValues(command);

    return Result( false, db_.SDiff(key, keys) );
  }
};

class SMoveCommand : public SetBaseCommand {
public:
  using DatabaseType = ISetDatabase;

  SMoveCommand(ISetDatabase& db) : SetBaseCommand(db, 3) {}
private:
  Result ExecuteImpl(const Command& command) override { 
    std::string source = command.args[0];
    std::string destination = command.args[1];
    std::string member = command.args[2];

    if (db_.Exists(destination) && !db_.IsSet(destination)) { return Result(true, "(error) wrongtype"); }   

    return Result( false, db_.SMove(source, destination, member) );
  }
};