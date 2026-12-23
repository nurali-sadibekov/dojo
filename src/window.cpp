#include "window.h"
#include <windows.h>
#include <cstring>
#include <cwchar>
#include <string>

namespace {

const int WIDTH = 800, HEIGHT = 600;
const int FONT_HEIGHT = 18;

bool relaunch() {
    char name[64] = "";
    GetClassNameA(GetConsoleWindow(), name, sizeof name);
    if (std::strcmp(name, "PseudoConsoleWindow") != 0 || GetEnvironmentVariableW(L"DOJO_RELAUNCHED", nullptr, 0))
        return false;

    wchar_t system[MAX_PATH], self[MAX_PATH];
    GetSystemDirectoryW(system, MAX_PATH);
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::wstring command = L"\"" + std::wstring(system) + L"\\conhost.exe\" \"" + self + L"\"";

    SetEnvironmentVariableW(L"DOJO_RELAUNCHED", L"1");
    STARTUPINFOW startup = {};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process;
    if (!CreateProcessW(nullptr, &command[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
        return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

bool useFont(HANDLE out, const wchar_t* name) {
    CONSOLE_FONT_INFOEX font = {};
    font.cbSize = sizeof font;
    font.dwFontSize.Y = FONT_HEIGHT;
    font.FontWeight = FW_NORMAL;
    std::wcscpy(font.FaceName, name);
    return SetCurrentConsoleFontEx(out, FALSE, &font) && GetCurrentConsoleFontEx(out, FALSE, &font) &&
           std::wcscmp(font.FaceName, name) == 0;
}

void setFont(HANDLE out, bool japanese) {
    if (japanese || !useFont(out, L"JetBrainsMono NFM")) useFont(out, L"MS Gothic");
}

void resize(HANDLE out) {
    CONSOLE_FONT_INFOEX font = {};
    font.cbSize = sizeof font;
    if (!GetCurrentConsoleFontEx(out, FALSE, &font) || !font.dwFontSize.X || !font.dwFontSize.Y) return;
    int dpi = GetDpiForSystem();
    int cellWidth = MulDiv(font.dwFontSize.X, dpi, 96);
    SHORT columns = (MulDiv(WIDTH, dpi, 96) - GetSystemMetrics(SM_CXVSCROLL)) / cellWidth;
    SHORT rows = MulDiv(HEIGHT, dpi, 96) / MulDiv(font.dwFontSize.Y, dpi, 96);

    SMALL_RECT smallest = {0, 0, 1, 1};
    SetConsoleWindowInfo(out, TRUE, &smallest);
    SetConsoleScreenBufferSize(out, {columns, rows});
    SMALL_RECT view = {0, 0, static_cast<SHORT>(columns - 1), static_cast<SHORT>(rows - 1)};
    SetConsoleWindowInfo(out, TRUE, &view);
}

void lock(HWND window) {
    SetWindowLongPtrW(window, GWL_STYLE, GetWindowLongPtrW(window, GWL_STYLE) & ~(WS_THICKFRAME | WS_MAXIMIZEBOX));
    HMENU menu = GetSystemMenu(window, FALSE);
    DeleteMenu(menu, SC_SIZE, MF_BYCOMMAND);
    DeleteMenu(menu, SC_MAXIMIZE, MF_BYCOMMAND);
    SetWindowPos(window, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void center(HWND window) {
    MONITORINFO monitor = {};
    monitor.cbSize = sizeof monitor;
    RECT frame;
    if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) || !GetWindowRect(window, &frame))
        return;
    const RECT& area = monitor.rcWork;
    int x = area.left + (area.right - area.left - (frame.right - frame.left)) / 2;
    int y = area.top + (area.bottom - area.top - (frame.bottom - frame.top)) / 2;
    SetWindowPos(window, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

}

void applyFont(bool japanese) {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    setFont(out, japanese);
    resize(out);
    lock(GetConsoleWindow());
}

bool setupWindow() {
    DWORD mode;
    if (!GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)) return true;
    if (relaunch()) return false;

    SetProcessDPIAware();
    SetConsoleTitleW(L"Dojo");
    applyFont(false);
    Sleep(100);
    center(GetConsoleWindow());
    return true;
}
