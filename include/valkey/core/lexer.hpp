#pragma once

#include <string>
#include <sstream>

#include "valkey/core/command.hpp"

class Lexer {
public:
  Command ParseLine(const std::string& line) {
    Command data;

    std::istringstream stream(line);
    stream >> data.com;

    for (char& c : data.com) {
      c = std::toupper(static_cast<unsigned char>(c));
    }

    std::string token;
    while (stream >> token) {
      data.args.push_back(token);
    }
    return data;
  }
};