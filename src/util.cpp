#include "util.h"
#include "colors.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <windows.h>

std::string trim(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r");
    size_t last = s.find_last_not_of(" \t\r");
    return first == std::string::npos ? "" : s.substr(first, last - first + 1);
}

namespace {

const SHORT SCROLLBACK = 500;
size_t linesPrinted = 0;

void countLines(size_t count) {
    linesPrinted += count;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!count || !GetConsoleScreenBufferInfo(out, &info)) return;
    size_t rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    if (linesPrinted + 1 >= rows && static_cast<size_t>(info.dwSize.Y) <= rows)
        SetConsoleScreenBufferSize(out, {info.dwSize.X, SCROLLBACK});
}

void removeScrollback() {
    linesPrinted = 0;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(out, &info)) return;
    SHORT rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    SMALL_RECT view = {0, 0, info.srWindow.Right, static_cast<SHORT>(rows - 1)};
    view.Right -= info.srWindow.Left;
    SetConsoleWindowInfo(out, TRUE, &view);
    SetConsoleScreenBufferSize(out, {info.dwSize.X, rows});
}

class LineCounter : public std::streambuf {
public:
    LineCounter() : target(std::cout.rdbuf(this)) {}
    ~LineCounter() override { std::cout.rdbuf(target); }

protected:
    int overflow(int c) override {
        if (c == traits_type::eof()) return traits_type::not_eof(c);
        countLines(c == '\n');
        return target->sputc(traits_type::to_char_type(c));
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        countLines(std::count(s, s + n, '\n'));
        return target->sputn(s, n);
    }
    int sync() override { return target->pubsync(); }

private:
    std::streambuf* target;
} lineCounter;

void moveToBottom() {
    std::cout << "\x1b[999;1H\x1b[2K";
}
}

namespace {

const std::string PLACEHOLDER = "h = help";

void waitForTyping() {
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    INPUT_RECORD record;
    DWORD count;
    while (PeekConsoleInputW(in, &record, 1, &count)) {
        if (count == 0) {
            WaitForSingleObject(in, INFINITE);
            continue;
        }
        const KEY_EVENT_RECORD& key = record.Event.KeyEvent;
        if (record.EventType == KEY_EVENT && key.bKeyDown && key.uChar.UnicodeChar) return;
        ReadConsoleInputW(in, &record, 1, &count);
    }
}

}

bool readLine(std::string& line) {
    moveToBottom();
    std::cout << "> ";
    DWORD mode;
    if (GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)) {
        std::cout << color::GRAY << PLACEHOLDER << color::RESET << "\x1b[" << PLACEHOLDER.size() << "D" << std::flush;
        waitForTyping();
        std::cout << "\x1b[K";
    }
    std::cout << std::flush;
    if (!std::getline(std::cin, line)) return false;
    line = trim(line);
    return true;
}

void clearScreen() {
    std::cout << "\x1b[2J\x1b[3J\x1b[H" << std::flush;
    removeScrollback();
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

bool parseSwap(const std::string& s, size_t count, size_t& a, size_t& b) {
    unsigned first, second;
    char extra;
    if (std::sscanf(s.c_str(), "%u > %u %c", &first, &second, &extra) != 2) return false;
    a = first;
    b = second;
    return a >= 1 && a <= count && b >= 1 && b <= count && a != b;
}

std::string narrow(const std::wstring& s) {
    int size = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string out(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], size, nullptr, nullptr);
    return out;
}

void print(const std::wstring& s) {
    std::cout << std::flush;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode, written;
    if (GetConsoleMode(out, &mode)) {
        countLines(std::count(s.begin(), s.end(), L'\n'));
        WriteConsoleW(out, s.data(), (DWORD)s.size(), &written, nullptr);
    } else std::cout << narrow(s) << std::flush;
}
