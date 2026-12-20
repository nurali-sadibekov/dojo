#include "calendar.h"
#include "dates.h"
#include "diary.h"
#include "finance.h"
#include "lists.h"
#include "storage.h"
#include "util.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace {

void showHelp() {
    clearScreen();
    std::cout << "<m> <d>    open day (12 5)\n"
                 "c <m> <d>  clear day (c 12 5)\n"
                 "< >        prev / next year\n"
                 "\nFeatures\n"
                 "g          goals\n"
                 "b          books\n"
                 "d <m> <d>  diary (d 12 5)\n"
                 "f <m> <d>  finance (f 12 5)\n"
                 "\nq          quit\n";
    waitForEnter();
}

bool parseDate(int year, const std::string& text, std::string& key) {
    std::istringstream in(text);
    int month, day;
    if (!(in >> month >> day) || month < 1 || month > 12 || day < 1 || day > daysIn(year, month)) return false;
    key = dateKey(year, month, day);
    return true;
}

enum class Kind { TODOS, DIARY, FINANCE };

void openDay(int year, const std::string& text, Kind kind) {
    std::string key;
    if (!parseDate(year, text, key)) return;
    int ty, tm, td;
    today(ty, tm, td);
    bool isToday = key == dateKey(ty, tm, td);
    if (kind == Kind::DIARY) manageDiary(key, "Diary " + key, isToday);
    else if (kind == Kind::FINANCE) manageFinance(key, "Finance " + key, isToday);
    else manageList('T', key, "Todos for " + key, isToday);
}

void clearDay(int year, const std::string& text) {
    std::string key;
    if (!parseDate(year, text, key)) return;
    size_t count = 0;
    for (const Item& it : items)
        if (it.type == 'T' && it.key == key) count++;
    if (count == 0 || !confirm("Delete " + std::to_string(count) + " todo(s) on " + key + "?")) return;

    for (size_t i = items.size(); i-- > 0;)
        if (items[i].type == 'T' && items[i].key == key) items.erase(items.begin() + i);
    save();
}

}

int main() {
    std::system("");
    load();

    int month, day, year;
    today(year, month, day);
    const int thisYear = year;

    std::string input;
    for (;;) {
        showYear(year);
        if (!readLine(input)) break;
        if (input.empty()) continue;

        std::string y = std::to_string(year);
        bool current = year == thisYear;
        if (input == "q") break;
        else if (input == "h" || input == "?") showHelp();
        else if (input == "<") { if (year > 1583) year--; }
        else if (input == ">") { if (year < 9999) year++; }
        else if (input == "g") manageList('G', y, "Goals " + y, current);
        else if (input == "b") manageList('B', y, "Bookshelf " + y, current);
        else if (input.rfind("c ", 0) == 0) clearDay(year, input.substr(2));
        else if (input.rfind("d ", 0) == 0) openDay(year, input.substr(2), Kind::DIARY);
        else if (input.rfind("f ", 0) == 0) openDay(year, input.substr(2), Kind::FINANCE);
        else openDay(year, input, Kind::TODOS);
    }
    return 0;
}
