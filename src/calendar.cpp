#include "calendar.h"
#include "colors.h"
#include "dates.h"
#include "storage.h"
#include "util.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

namespace {

const int CELL_WIDTH = 20;
const int COLUMNS = 4;
const int ROWS = 12 / COLUMNS;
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

void showGoals(const std::string& year) {
    bool any = false;
    for (const Item& it : items) {
        if (it.type != 'G' || it.key != year) continue;
        std::cout << '[' << (it.done ? 'x' : ' ') << "] " << it.text << "\n";
        any = true;
    }
    if (any) std::cout << "\n";
}

std::string colorize(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case PURPLE: out += color::PURPLE; break;
            case RED: out += color::RED; break;
            case GREEN: out += color::GREEN; break;
            case YELLOW: out += color::YELLOW; break;
            case RESET: out += color::RESET; break;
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
    std::cout << title << "\n\n";
    showGoals(title);
    for (int row = 0; row < ROWS; row++) {
        std::vector<std::string> block[COLUMNS];
        for (int col = 0; col < COLUMNS; col++)
            block[col] = monthBlock(year, row * COLUMNS + col + 1, ty, tm, td);

        std::vector<std::string> joined(BLOCK_LINES);
        for (int i = 0; i < BLOCK_LINES; i++)
            for (int col = 0; col < COLUMNS; col++) joined[i] += (col ? "  " : "") + block[col][i];
        while (!joined.empty() && trim(joined.back()).empty()) joined.pop_back();

        for (const std::string& line : joined) std::cout << colorize(line) << "\n";
        if (row < ROWS - 1) std::cout << "\n";
    }
}
