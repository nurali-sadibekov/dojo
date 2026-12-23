#pragma once
#include <string>

namespace color {

extern const std::string RESET;
extern const std::string BOLD;
extern const std::string PURPLE;
extern const std::string RED;
extern const std::string GREEN;
extern const std::string YELLOW;
extern const std::string WHITE;
extern const std::string GRAY;

std::wstring wide(const std::string& code);

}
