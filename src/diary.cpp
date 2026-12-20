#include "diary.h"
#include "storage.h"
#include "util.h"
#include <iostream>

namespace {

Item* findDiary(const std::string& key) {
    for (Item& it : items)
        if (it.type == 'D' && it.key == key) return &it;
    return nullptr;
}

void setDiary(const std::string& key, const std::string& text) {
    Item* diary = findDiary(key);
    if (diary) diary->text = text;
    else items.push_back({'D', key, false, text});
    save();
}

void deleteDiary(const std::string& key) {
    for (size_t i = 0; i < items.size(); i++) {
        if (items[i].type == 'D' && items[i].key == key) {
            items.erase(items.begin() + i);
            break;
        }
    }
    save();
}

void showHelp() {
    clearScreen();
    std::cout << "a <text>   add paragraph\n"
                 "e <text>   replace diary\n"
                 "d          delete diary\n"
                 "\nb          back\n";
    waitForEnter();
}

}

void manageDiary(const std::string& key, const std::string& title, bool highlight) {
    std::string input;
    for (;;) {
        Item* diary = findDiary(key);

        clearScreen();
        std::cout << (highlight ? purple(title) : title) << "\n\n";
        std::cout << (diary && !diary->text.empty() ? diary->text : "(empty)") << "\n";
        std::cout << "\nh = help\n";

        if (!readLine(input)) return;
        if (input.empty()) continue;

        char command = input[0];
        std::string arg = trim(input.substr(1));

        if (input == "h" || input == "?") {
            showHelp();
        } else if (command == 'b') {
            return;
        } else if (command == 'a' && !arg.empty()) {
            setDiary(key, diary && !diary->text.empty() ? diary->text + "\n\n" + arg : arg);
        } else if (command == 'e' && !arg.empty()) {
            setDiary(key, arg);
        } else if (input == "d" && diary && confirm("Delete this diary?")) {
            deleteDiary(key);
        }
    }
}
