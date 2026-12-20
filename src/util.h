#pragma once
#include <string>

std::string trim(const std::string& s);
bool readLine(std::string& line);
std::string purple(const std::string& s);
void clearScreen();
void waitForEnter();
bool confirm(const std::string& question);
