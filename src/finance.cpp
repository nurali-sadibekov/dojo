#include "finance.h"
#include "storage.h"
#include "util.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <vector>

namespace {

double signedAmount(const Item& it) {
    return std::strtod(it.text.c_str(), nullptr);
}

std::string format(double value) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", value);
    return buf;
}

std::vector<size_t> entriesOf(const std::string& key) {
    std::vector<size_t> indexes;
    for (size_t i = 0; i < items.size(); i++)
        if (items[i].type == 'F' && items[i].key == key) indexes.push_back(i);
    return indexes;
}

void showHelp() {
    clearScreen();
    std::cout << "i <amount> [note]   add income\n"
                 "o <amount> [note]   add outcome\n"
                 "d <n>               delete\n"
                 "\nb                   back\n";
    waitForEnter();
}

void show(const std::string& title, bool highlight, const std::vector<size_t>& indexes) {
    double income = 0, outcome = 0;
    for (size_t i : indexes) {
        double amount = signedAmount(items[i]);
        (amount >= 0 ? income : outcome) += std::fabs(amount);
    }

    clearScreen();
    std::cout << (highlight ? purple(title) : title) << "\n\n";
    std::cout << "Income:  " << format(income) << "\nOutcome: " << format(outcome) << "\nTotal:   "
              << format(income - outcome) << "\n\n";
    if (indexes.empty()) std::cout << "(empty)\n";
    for (size_t n = 0; n < indexes.size(); n++) std::cout << n + 1 << ". " << items[indexes[n]].text << "\n";
    std::cout << "\nh = help\n";
}

void add(const std::string& key, bool income, const std::string& arg) {
    std::istringstream in(arg);
    double amount;
    if (!(in >> amount) || !std::isfinite(amount) || amount <= 0) return;

    std::string note;
    std::getline(in, note);
    note = trim(note);

    std::string text = (income ? "+" : "-") + format(amount) + (note.empty() ? "" : " " + note);
    items.push_back({'F', key, false, text});
    save();
}

}

void manageFinance(const std::string& key, const std::string& title, bool highlight) {
    std::string input;
    for (;;) {
        std::vector<size_t> indexes = entriesOf(key);
        show(title, highlight, indexes);
        if (!readLine(input)) return;
        if (input.empty()) continue;

        char command = input[0];
        std::string arg = trim(input.substr(1));

        if (input == "h" || input == "?") {
            showHelp();
        } else if (command == 'b') {
            return;
        } else if (command == 'i' || command == 'o') {
            add(key, command == 'i', arg);
        } else if (command == 'd') {
            size_t n = std::strtoul(arg.c_str(), nullptr, 10);
            if (n < 1 || n > indexes.size()) continue;
            items.erase(items.begin() + indexes[n - 1]);
            save();
        }
    }
}
