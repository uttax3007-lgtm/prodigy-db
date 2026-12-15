#pragma once
#include <string>
#include <vector>
namespace prodigy {
struct Token { std::string value; int line=1, column=1; bool quoted=false; };
std::vector<Token> tokenize(const std::string& sql);
std::vector<std::string> splitStatements(const std::string& input);
}
