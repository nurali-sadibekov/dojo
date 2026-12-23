#include "colors.h"

namespace color {

const std::string RESET = "\x1b[0m";
const std::string BOLD = "\x1b[1m";
const std::string PURPLE = "\x1b[1;35m";
const std::string RED = "\x1b[31m";
const std::string GREEN = "\x1b[32m";
const std::string YELLOW = "\x1b[33m";
const std::string WHITE = "\x1b[1;97m";
const std::string GRAY = "\x1b[90m";

std::wstring wide(const std::string& code) {
    return std::wstring(code.begin(), code.end());
}

}
