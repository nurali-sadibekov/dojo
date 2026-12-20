#include "storage.h"
#include <fstream>
#include <sstream>

namespace {

const char* const FILE_NAME = "dojo.dat";

std::string escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

std::string unescape(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size() && (s[i + 1] == '\\' || s[i + 1] == 'n')) {
            out += s[i + 1] == 'n' ? '\n' : '\\';
            i++;
        } else {
            out += s[i];
        }
    }
    return out;
}

void add(char type, const std::string& key, bool done, const std::string& text) {
    if (type == 'D') {
        for (Item& it : items) {
            if (it.type == 'D' && it.key == key) {
                it.text += text.empty() ? "" : (it.text.empty() ? "" : "\n\n") + text;
                return;
            }
        }
    }
    items.push_back({type, key, done, text});
}

}

std::vector<Item> items;

void load() {
    std::ifstream in(FILE_NAME);
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        std::string type, key, done, text;
        std::getline(ss, type, '\t');
        std::getline(ss, key, '\t');
        std::getline(ss, done, '\t');
        std::getline(ss, text);
        if (!type.empty() && !done.empty()) add(type[0], key, done == "1", unescape(text));
    }
}

void save() {
    std::ofstream out(FILE_NAME, std::ios::trunc);
    for (const Item& it : items)
        out << it.type << '\t' << it.key << '\t' << (it.done ? 1 : 0) << '\t' << escape(it.text) << '\n';
}
