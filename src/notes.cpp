#include "notes.h"
#include "colors.h"
#include "storage.h"
#include "util.h"
#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>


namespace {

const size_t PAD_LEFT = 4, PAD_RIGHT = 4, PAD_TOP = 1;

enum Field { HEADING, BODY };

struct Row {
    Field field;
    size_t start, length;
};

std::wstring widen(const std::string& s) {
    int size = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], size);
    return out;
}

bool isLowSurrogate(wchar_t c) {
    return c >= 0xDC00 && c <= 0xDFFF;
}

size_t charBefore(const std::wstring& s, size_t pos) {
    return pos >= 2 && isLowSurrogate(s[pos - 1]) ? 2 : 1;
}

size_t charAt(const std::wstring& s, size_t pos) {
    return pos + 1 < s.size() && isLowSurrogate(s[pos + 1]) ? 2 : 1;
}

void wrap(std::vector<Row>& rows, Field field, const std::wstring& text, size_t width) {
    size_t start = 0;
    for (;;) {
        size_t newline = text.find(L'\n', start);
        size_t end = newline == std::wstring::npos ? text.size() : newline;
        while (end - start > width) {
            size_t space = text.rfind(L' ', start + width);
            size_t next = space != std::wstring::npos && space >= start ? space + 1 : start + width;
            if (isLowSurrogate(text[next])) next--;
            rows.push_back({field, start, next - start});
            start = next;
        }
        rows.push_back({field, start, end - start});
        if (newline == std::wstring::npos) return;
        start = newline + 1;
    }
}

bool continues(const std::vector<Row>& rows, size_t i) {
    return i + 1 < rows.size() && rows[i + 1].field == rows[i].field && rows[i + 1].start == rows[i].start + rows[i].length;
}

std::vector<size_t> columnsOf(const std::wstring& text, const Row& row, bool justify, size_t width) {
    std::wstring part = text.substr(row.start, row.length);
    size_t visible = part.find_last_not_of(L' ') + 1;
    size_t indent = std::min(part.find_first_not_of(L' '), visible);
    size_t gaps = std::count(part.begin() + indent, part.begin() + visible, L' ');
    size_t extra = justify && gaps && visible < width ? width - visible : 0;

    std::vector<size_t> columns;
    size_t added = 0, gap = 0;
    for (size_t i = 0; i <= part.size(); i++) {
        columns.push_back(std::min(i + added, width));
        if (extra && i >= indent && i < visible && part[i] == L' ') {
            gap++;
            added = extra * gap / gaps;
        }
    }
    return columns;
}

class Editor {
public:
    Editor(size_t index, bool isNew) : index(index), stored(!isNew) {
        if (stored) {
            std::wstring all = widen(items[index].text);
            size_t newline = all.find(L'\n');
            text[HEADING] = all.substr(0, newline);
            if (newline != std::wstring::npos) text[BODY] = all.substr(newline + 1);
        }
        field = stored ? BODY : HEADING;
        pos = text[field].size();
    }

    void run() {
        HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
        bool open = true;
        clearScreen();
        while (open) {
            draw();
            DWORD pending = 0;
            do {
                INPUT_RECORD record;
                DWORD read;
                if (!ReadConsoleInputW(in, &record, 1, &read)) {
                    open = false;
                    break;
                }
                if (record.EventType == KEY_EVENT) open = handle(record.Event.KeyEvent);
                if (!GetNumberOfConsoleInputEvents(in, &pending)) pending = 0;
            } while (open && pending > 0);
            autoSave();
        }
    }

private:
    size_t index;
    bool stored;
    std::wstring text[2];
    Field field;
    size_t pos, top = 0, width = 79, height = 20;
    bool changed = false;

    void autoSave() {
        if (!changed) return;
        changed = false;
        bool empty = text[HEADING].empty() && text[BODY].empty();
        if (empty) {
            if (!stored) return;
            items.erase(items.begin() + index);
        } else {
            std::string value = narrow(text[HEADING] + L'\n' + text[BODY]);
            if (stored) items[index].text = value;
            else items.insert(items.begin() + index, {'N', "", false, value});
        }
        stored = !empty;
        save();
    }

    std::vector<Row> layout() const {
        std::vector<Row> rows;
        wrap(rows, HEADING, text[HEADING], width);
        wrap(rows, BODY, text[BODY], width);
        return rows;
    }

    size_t cursorRow(const std::vector<Row>& rows) const {
        size_t found = 0;
        for (size_t i = 0; i < rows.size(); i++)
            if (rows[i].field == field && rows[i].start <= pos) found = i;
        return found;
    }

    void moveRows(int delta) {
        std::vector<Row> rows = layout();
        size_t current = cursorRow(rows);
        const Row& from = rows[current];
        size_t column = columnsOf(text[from.field], from, continues(rows, current), width)[pos - from.start];
        long target = std::max(0L, std::min((long)rows.size() - 1, (long)current + delta));
        const Row& row = rows[target];
        field = row.field;
        std::vector<size_t> columns = columnsOf(text[field], row, continues(rows, target), width);
        size_t last = continues(rows, target) && row.length ? row.length - 1 : row.length;
        size_t offset = 0;
        while (offset < last && columns[offset + 1] <= column) offset++;
        pos = row.start + offset;
        if (pos < text[field].size() && isLowSurrogate(text[field][pos])) pos--;
    }

    void insert(wchar_t c) {
        text[field].insert(pos++, 1, c);
        changed = true;
    }

    void newLine() {
        if (field == BODY) {
            insert(L'\n');
        } else {
            field = BODY;
            pos = 0;
        }
    }

    void backspace() {
        if (pos > 0) {
            size_t n = charBefore(text[field], pos);
            pos -= n;
            text[field].erase(pos, n);
            changed = true;
        } else if (field == BODY) {
            field = HEADING;
            pos = text[HEADING].size();
        }
    }

    void erase() {
        if (pos < text[field].size()) {
            text[field].erase(pos, charAt(text[field], pos));
            changed = true;
        }
    }

    void left() {
        if (pos > 0) pos -= charBefore(text[field], pos);
        else if (field == BODY) field = HEADING, pos = text[HEADING].size();
    }

    void right() {
        if (pos < text[field].size()) pos += charAt(text[field], pos);
        else if (field == HEADING) field = BODY, pos = 0;
    }

    bool handle(const KEY_EVENT_RECORD& key) {
        wchar_t c = key.uChar.UnicodeChar;
        if (!key.bKeyDown && !(key.wVirtualKeyCode == VK_MENU && c)) return true;

        for (int i = 0; i < std::max<int>(1, key.wRepeatCount); i++) {
            std::vector<Row> rows;
            switch (key.wVirtualKeyCode) {
                case VK_ESCAPE: return false;
                case VK_RETURN: newLine(); break;
                case VK_BACK: backspace(); break;
                case VK_DELETE: erase(); break;
                case VK_LEFT: left(); break;
                case VK_RIGHT: right(); break;
                case VK_UP: moveRows(-1); break;
                case VK_DOWN: moveRows(1); break;
                case VK_PRIOR: moveRows(-(int)height); break;
                case VK_NEXT: moveRows((int)height); break;
                case VK_HOME:
                    rows = layout();
                    pos = rows[cursorRow(rows)].start;
                    break;
                case VK_END: {
                    rows = layout();
                    size_t current = cursorRow(rows);
                    pos = rows[current].start + rows[current].length;
                    if (cursorRow(rows) != current) pos--;
                    break;
                }
                case VK_TAB:
                    for (int s = 0; s < 4; s++) insert(L' ');
                    break;
                default:
                    if (c >= 32 && c != 127) insert(c);
            }
        }
        return true;
    }

    void draw() {
        CONSOLE_SCREEN_BUFFER_INFO info;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
            int columns = info.srWindow.Right - info.srWindow.Left + 1;
            width = std::max(10, columns - (int)(PAD_LEFT + PAD_RIGHT));
            height = std::max(2, info.srWindow.Bottom - info.srWindow.Top + 1 - (int)PAD_TOP - 3);
        }

        std::vector<Row> rows = layout();
        size_t current = cursorRow(rows);
        if (current < top) top = current;
        if (current >= top + height) top = current - height + 1;

        std::wstring frame = L"\x1b[?25l\x1b[2J\x1b[3J\x1b[H";
        frame += std::wstring(PAD_TOP, L'\n');
        std::wstring padding(PAD_LEFT, L' ');
        size_t line = PAD_TOP + 1, cursorLine = line, cursorColumn = 0;
        for (size_t i = top; i < rows.size() && i < top + height; i++) {
            const Row& row = rows[i];
            if (row.field == BODY && i > 0 && rows[i - 1].field == HEADING) {
                frame += L"\r\n";
                line++;
            }
            std::vector<size_t> columns = columnsOf(text[row.field], row, continues(rows, i), width);
            if (i == current) {
                cursorLine = line;
                cursorColumn = columns[pos - row.start];
            }
            std::wstring part;
            for (size_t c = 0; c < row.length; c++) {
                wchar_t ch = text[row.field][row.start + c];
                if (columns[c] >= width && ch == L' ') continue;
                if (columns[c] > part.size()) part.append(columns[c] - part.size(), L' ');
                part += ch;
            }
            frame += padding;
            if (row.field == HEADING && text[HEADING].empty()) frame += color::wide(color::GRAY) + L"Heading" + color::wide(color::RESET);
            else if (row.field == HEADING) frame += color::wide(color::BOLD) + part + color::wide(color::RESET);
            else frame += part;
            frame += L"\r\n";
            line++;
        }
        frame += L"\x1b[999;1H" + padding + color::wide(color::GRAY) + L"esc" + color::wide(color::RESET);
        frame += L"\x1b[" + std::to_wstring(cursorLine) + L";" + std::to_wstring(PAD_LEFT + cursorColumn + 1) + L"H\x1b[?25h";
        print(frame);
    }
};

std::vector<size_t> noteIndexes() {
    std::vector<size_t> indexes;
    for (size_t i = 0; i < items.size(); i++)
        if (items[i].type == 'N') indexes.push_back(i);
    return indexes;
}

void showHelp() {
    clearScreen();
    std::cout << "a           new note\n"
                 "<n>         open note\n"
                 "d <n>       delete\n"
                 "<n> > <m>   swap\n"
                 "\nb           back\n";
    waitForEnter();
}

void showNotes(const std::vector<size_t>& indexes) {
    clearScreen();
    std::cout << "Notes\n\n";
    if (indexes.empty()) std::cout << "(empty)\n";
    for (size_t n = 0; n < indexes.size(); n++) {
        const std::string& text = items[indexes[n]].text;
        std::string heading = text.substr(0, text.find('\n'));
        print(std::to_wstring(n + 1) + L". " + widen(heading.empty() ? "(untitled)" : heading) + L"\n");
    }
}

}

void manageNotes() {
    std::string input;
    for (;;) {
        std::vector<size_t> indexes = noteIndexes();
        showNotes(indexes);
        if (!readLine(input)) return;
        if (input.empty()) continue;

        size_t a, b;
        if (input == "h" || input == "?") {
            showHelp();
        } else if (input == "b") {
            return;
        } else if (input == "a") {
            Editor(indexes.empty() ? items.size() : indexes.front(), true).run();
        } else if (parseSwap(input, indexes.size(), a, b)) {
            std::swap(items[indexes[a - 1]], items[indexes[b - 1]]);
            save();
        } else if (input.find('>') == std::string::npos) {
            bool remove = input[0] == 'd';
            size_t n = std::strtoul(input.c_str() + (remove ? 1 : 0), nullptr, 10);
            if (n < 1 || n > indexes.size()) continue;
            if (!remove) {
                Editor(indexes[n - 1], false).run();
            } else if (confirm("Delete this note?")) {
                items.erase(items.begin() + indexes[n - 1]);
                save();
            }
        }
    }
}
