#include "lists.h"
#include "storage.h"
#include "util.h"
#include <iostream>
#include <sstream>
#include <vector>

namespace {

void showHelp() {
    clearScreen();
    std::cout << "a <text>       add\n"
                 "x <n>          done / undone\n"
                 "e <n> <text>   edit\n"
                 "d <n>          delete\n"
                 "\nb              back\n";
    waitForEnter();
}

void showList(const std::string& title, bool highlight, const std::vector<size_t>& indexes) {
    clearScreen();
    std::cout << (highlight ? purple(title) : title) << "\n\n";
    if (indexes.empty()) std::cout << "(empty)\n";
    for (size_t n = 0; n < indexes.size(); n++) {
        const Item& it = items[indexes[n]];
        std::cout << n + 1 << ". [" << (it.done ? 'x' : ' ') << "] " << it.text << "\n";
    }
    std::cout << "\nh = help\n";
}

}

void manageList(char type, const std::string& key, const std::string& title, bool highlight) {
    std::string input;
    for (;;) {
        std::vector<size_t> indexes;
        for (size_t i = 0; i < items.size(); i++)
            if (items[i].type == type && items[i].key == key) indexes.push_back(i);

        showList(title, highlight, indexes);
        if (!readLine(input)) return;
        if (input.empty()) continue;

        char command = input[0];
        std::string arg = trim(input.substr(1));

        if (input == "h" || input == "?") {
            showHelp();
            continue;
        }
        if (command == 'b') return;
        if (command == 'a') {
            if (arg.empty()) continue;
            items.push_back({type, key, false, arg});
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
