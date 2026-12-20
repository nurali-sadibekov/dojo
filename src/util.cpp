#include "util.h"
#include <iostream>

std::string trim(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r");
    size_t last = s.find_last_not_of(" \t\r");
    return first == std::string::npos ? "" : s.substr(first, last - first + 1);
}

namespace {
void moveToBottom() {
    std::cout << "\x1b[999;1H\x1b[2K";
}
}

bool readLine(std::string& line) {
    moveToBottom();
    std::cout << "> " << std::flush;
    if (!std::getline(std::cin, line)) return false;
    line = trim(line);
    return true;
}

std::string purple(const std::string& s) {
    return "\x1b[1;35m" + s + "\x1b[0m";
}

void clearScreen() {
    std::cout << "\x1b[2J\x1b[3J\x1b[H" << std::flush;
}

void waitForEnter() {
    moveToBottom();
    std::cout << "Enter to continue" << std::flush;
    std::string ignored;
    std::getline(std::cin, ignored);
}

bool confirm(const std::string& question) {
    moveToBottom();
    std::cout << question << " (y/n) " << std::flush;
    std::string answer;
    std::getline(std::cin, answer);
    answer = trim(answer);
    return answer == "y" || answer == "Y";
}
