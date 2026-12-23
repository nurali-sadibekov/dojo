#include "lists.h"
#include "finance.h"
#include "storage.h"
#include "util.h"
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>

namespace {

void showHelp(char type) {
    clearScreen();
    std::cout << "a <text>       add\n"
                 "x <n>          done / undone\n"
                 "e <n> <text>   edit\n"
                 "d <n>          delete\n";
    if (type == 'G') std::cout << "<n> > <m>      swap\n";
    if (type == 'T') std::cout << "\nf              finance\n";
    std::cout << "\nb              back\n";
    waitForEnter();
}

void showList(const std::string& title, const std::vector<size_t>& indexes) {
    clearScreen();
    std::cout << title << "\n\n";
    if (indexes.empty()) std::cout << "(empty)\n";
    for (size_t n = 0; n < indexes.size(); n++) {
        const Item& it = items[indexes[n]];
        std::cout << n + 1 << ". [" << (it.done ? 'x' : ' ') << "] " << it.text << "\n";
    }
}

}

void manageList(char type, const std::string& key, const std::string& title) {
    std::string input;
    for (;;) {
        std::vector<size_t> indexes;
        for (size_t i = 0; i < items.size(); i++)
            if (items[i].type == type && items[i].key == key) indexes.push_back(i);

        showList(title, indexes);
        if (!readLine(input)) return;
        if (input.empty()) continue;

        char command = input[0];
        std::string arg = trim(input.substr(1));

        if (input == "h" || input == "?") {
            showHelp(type);
            continue;
        }
        if (command == 'b') return;
        if (input == "f" && type == 'T') {
            manageFinance(key, "Finance " + key);
            continue;
        }
        if (command == 'a') {
            if (arg.empty()) continue;
            items.push_back({type, key, false, arg});
            save();
            continue;
        }

        size_t a, b;
        if (type == 'G' && parseSwap(input, indexes.size(), a, b)) {
            std::swap(items[indexes[a - 1]], items[indexes[b - 1]]);
            save();
            continue;
        }

        std::istringstream args(arg);
        size_t n = 0;
        args >> n;
        if (n < 1 || n > indexes.size()) continue;
        size_t index = indexes[n - 1];

        if (command == 'x') {
            items[index].done = !items[index].done;
        } else if (command == 'd') {
            items.erase(items.begin() + index);
        } else if (command == 'e') {
            std::string text;
            std::getline(args, text);
            text = trim(text);
            if (text.empty()) continue;
            items[index].text = text;
        } else {
            continue;
        }
        save();
    }
}
