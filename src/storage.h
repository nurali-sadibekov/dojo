#pragma once
#include <string>
#include <vector>

struct Item {
    char type;
    std::string key;
    bool done;
    std::string text;
};

extern std::vector<Item> items;

void load();
void save();
