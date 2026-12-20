#include "calendar.h"
#include "dates.h"
#include "storage.h"
#include "util.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

namespace {

const int CELL_WIDTH = 21;
const int BLOCK_LINES = 8;

const char PURPLE = '\x01';
const char RESET = '\x02';
const char RED = '\x03';
const char GREEN = '\x04';
const char YELLOW = '\x05';

enum Status { NONE, OPEN, DONE };

Status dayStatus(const std::string& key) {
    Status status = NONE;
    for (const Item& it : items) {
        if (it.type != 'T' || it.key != key) continue;
        if (!it.done) return OPEN;
        status = DONE;
    }
    return status;
}

char dayColor(bool isToday, Status status, bool weekend) {
    if (isToday) return PURPLE;
    if (status == OPEN) return YELLOW;
    if (status == DONE) return GREEN;
    return weekend ? RED : 0;
}

std::vector<std::string> monthBlock(int year, int month, int todayYear, int todayMonth, int todayDay) {
    static const char* const names[] = {"January", "February", "March",     "April",   "May",      "June",
                                        "July",    "August",   "September", "October", "November", "December"};
    std::string name = names[month - 1];
    std::vector<std::string> lines;
    lines.push_back(std::string((CELL_WIDTH - name.size()) / 2, ' ') + name);
    lines.push_back("Mo Tu We Th Fr " + std::string(1, RED) + "Sa Su" + RESET);

    std::string row(3 * weekday(year, month, 1), ' ');
    for (int day = 1; day <= daysIn(year, month); day++) {
        char num[8];
        std::snprintf(num, sizeof num, "%2d", day);
        bool isToday = year == todayYear && month == todayMonth && day == todayDay;
        int wd = weekday(year, month, day);
        char color = dayColor(isToday, dayStatus(dateKey(year, month, day)), wd >= 5);
        row += color ? color + std::string(num) + RESET : std::string(num);
        row += ' ';
        if (wd == 6) {
            lines.push_back(row);
            row.clear();
        }
    }
    if (!row.empty()) lines.push_back(row);
    lines.resize(BLOCK_LINES);

    for (std::string& line : lines) {
        size_t hidden = 0;
        for (char c : line)
            if (c >= PURPLE && c <= YELLOW) hidden++;
        line.resize(CELL_WIDTH + hidden, ' ');
    }
    return lines;
}

std::string colorize(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case PURPLE: out += "\x1b[1;35m"; break;
            case RED: out += "\x1b[31m"; break;
            case GREEN: out += "\x1b[32m"; break;
            case YELLOW: out += "\x1b[33m"; break;
            case RESET: out += "\x1b[0m"; break;
            default: out += c;
        }
    }
    return out;
}

}

void showYear(int year) {
    int ty, tm, td;
    today(ty, tm, td);

    clearScreen();
    std::string title = std::to_string(year);
    std::cout << (year == ty ? purple(title) : title) << "\n\n";
    for (int row = 0; row < 4; row++) {
        std::vector<std::string> block[3];
        for (int col = 0; col < 3; col++) block[col] = monthBlock(year, row * 3 + col + 1, ty, tm, td);

        int lines = BLOCK_LINES;
        if (row == 3)
            while (lines > 2 && trim(block[0][lines - 1] + block[1][lines - 1] + block[2][lines - 1]).empty()) lines--;

        for (int i = 0; i < lines; i++)
            std::cout << colorize(block[0][i] + "  " + block[1][i] + "  " + block[2][i]) << "\n";
        if (row < 3) std::cout << "\n";
    }
    std::cout << "\nh = help\n";
}
