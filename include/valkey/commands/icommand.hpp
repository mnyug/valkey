#pragma once

#include "valkey/core/command.hpp"
#include "valkey/core/result.hpp"

class ICommand {
public:
  virtual ~ICommand() = default;
  virtual Result Execute(const Command& command) = 0;
};