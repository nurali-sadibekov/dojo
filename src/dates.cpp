#include "dates.h"
#include <cstdio>
#include <ctime>

namespace {
bool isLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}
}

int daysIn(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 2 && isLeap(year) ? 29 : days[month - 1];
}

int weekday(int year, int month, int day) {
    static const int offset[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (month < 3) year--;
    int sundayFirst = (year + year / 4 - year / 100 + year / 400 + offset[month - 1] + day) % 7;
    return (sundayFirst + 6) % 7;
}

std::string dateKey(int year, int month, int day) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", year, month, day);
    return buf;
}

void today(int& year, int& month, int& day) {
    std::time_t now = std::time(nullptr);
    std::tm* t = std::localtime(&now);
    year = t->tm_year + 1900;
    month = t->tm_mon + 1;
    day = t->tm_mday;
}
