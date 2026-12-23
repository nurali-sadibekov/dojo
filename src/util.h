#pragma once
#include <string>

std::string trim(const std::string& s);
bool readLine(std::string& line);
void clearScreen();
void waitForEnter();
bool confirm(const std::string& question);
std::string narrow(const std::wstring& s);
void print(const std::wstring& s);
bool parseSwap(const std::string& s, size_t count, size_t& a, size_t& b);
