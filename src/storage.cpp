#include "storage.h"
#include <cstdio>
#include <filesystem>
#include <windows.h>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>

namespace {

namespace fs = std::filesystem;

struct DataFile {
    char type;
    const wchar_t* name;
};

const DataFile FILES[] = {{'T', L"todos.dat"}, {'G', L"goals.dat"},     {'B', L"books.dat"},
                          {'N', L"notes.dat"}, {'F', L"finance.dat"}};

const wchar_t* const LEGACY_FILE = L"dojo.dat";

std::map<char, std::string> written;

fs::path dataFolder() {
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::ifstream config(fs::path(self).replace_filename(L"dojo.cfg"));
    std::string folder;
    std::getline(config, folder);
    if (folder.rfind("\xEF\xBB\xBF", 0) == 0) folder.erase(0, 3);
    while (!folder.empty() && folder.back() == '\r') folder.pop_back();
    return folder.empty() ? fs::path(L".") : fs::u8path(folder);
}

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

}

std::vector<Item> items;

namespace {

bool read(const fs::path& file) {
    std::ifstream in(file);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        std::string type, key, done, text;
        std::getline(ss, type, '\t');
        std::getline(ss, key, '\t');
        std::getline(ss, done, '\t');
        std::getline(ss, text);
        if (!type.empty() && type != "D" && !done.empty()) items.push_back({type[0], key, done == "1", unescape(text)});
    }
    return true;
}

std::string serialize(char type) {
    std::ostringstream out;
    for (const Item& it : items)
        if (it.type == type)
            out << it.type << '\t' << it.key << '\t' << (it.done ? 1 : 0) << '\t' << escape(it.text) << '\n';
    return out.str();
}

bool write(const fs::path& file, const std::string& content) {
    fs::path temp = file;
    temp += L".tmp";
    std::ofstream out(temp, std::ios::trunc);
    out << content;
    out.close();
    if (out && MoveFileExW(temp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    std::error_code ignored;
    fs::remove(temp, ignored);
    return false;
}

bool backUp(const fs::path& file, const fs::path& backup) {
    std::ifstream in(file);
    std::string line, kept;
    while (std::getline(in, line))
        if (line.rfind("D\t", 0) != 0) kept += line + '\n';
    in.close();
    std::error_code ignored;
    return write(backup, kept) && fs::remove(file, ignored);
}

}

void load() {
    const fs::path folder = dataFolder();
    std::error_code ignored;
    fs::remove(folder / L"diary.dat", ignored);
    bool found = false;
    for (const DataFile& file : FILES) {
        if (read(folder / file.name)) found = true;
        written[file.type] = serialize(file.type);
    }
    if (found || !read(folder / LEGACY_FILE)) return;

    written.clear();
    save();
    for (const DataFile& file : FILES)
        if (written[file.type] != serialize(file.type)) return;
    backUp(folder / LEGACY_FILE, folder / L"dojo.dat.bak");
}

void save() {
    const fs::path folder = dataFolder();
    std::error_code ignored;
    fs::create_directories(folder, ignored);
    for (const DataFile& file : FILES) {
        std::string content = serialize(file.type);
        if (content != written[file.type] && write(folder / file.name, content)) written[file.type] = content;
    }
}
