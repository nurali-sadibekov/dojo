#include "calendar.h"
#include "dates.h"
#include "lists.h"
#include "notes.h"
#include "splash.h"
#include "storage.h"
#include "util.h"
#include "window.h"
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
                 "\n"
                 "g          goals\n"
                 "b          books\n"
                 "n          notes\n"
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

void openDay(int year, const std::string& text) {
    std::string key;
    if (!parseDate(year, text, key)) return;
    manageList('T', key, "Todos for " + key);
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
    if (!setupWindow()) return 0;
    std::system("");
    load();
    showSplash();

    int month, day, year;
    today(year, month, day);

    std::string input;
    for (;;) {
        showYear(year);
        if (!readLine(input)) break;
        if (input.empty()) continue;

        std::string y = std::to_string(year);
        if (input == "q") break;
        else if (input == "h" || input == "?") showHelp();
        else if (input == "<") { if (year > 1583) year--; }
        else if (input == ">") { if (year < 9999) year++; }
        else if (input == "g") manageList('G', y, "Goals " + y);
        else if (input == "b") manageList('B', y, "Bookshelf " + y);
        else if (input == "n") manageNotes();
        else if (input.rfind("c ", 0) == 0) clearDay(year, input.substr(2));
        else openDay(year, input);
    }
    return 0;
}
