#include "splash.h"
#include "colors.h"
#include "util.h"
#include "window.h"
#include <windows.h>
#include <string>

void showSplash() {
    static const wchar_t* const logo[] = {
        L"    /",
        L" __/ __ o __",
        L"(_/_(_)/_(_)",
        L"      /",
        L"    -'",
    };
    applyFont(true);
    CONSOLE_SCREEN_BUFFER_INFO info;
    bool known = GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
    int width = known ? info.dwSize.X : 80;
    int height = known ? info.srWindow.Bottom - info.srWindow.Top + 1 : 25;
    auto pad = [width](int length) { return std::wstring(width > length ? (width - length) / 2 : 0, L' '); };
    const std::wstring logoPad = pad(13);

    std::wstring screen(height > 10 ? (height - 10) / 2 : 0, L'\n');
    for (const wchar_t* line : logo) screen += color::wide(color::RED) + logoPad + line + L"\n";
    screen += L"\n\n" + pad(36) + color::wide(color::WHITE) + L"「まだ僕の柔道人生は終わっていない」" + color::wide(color::RESET) + L"\n\n";
    screen += pad(19) + color::wide(color::GRAY) + L"— Joshiro Maruyama" + color::wide(color::RESET) + L"\n";

    clearScreen();
    print(screen);
    waitForEnter();
    clearScreen();
    applyFont(false);
}
