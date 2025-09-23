#include "Menu.h"
#include <windows.h>
#include <iostream>
#include <string>

static void clear() {
    // ANSI clear; works in recent Windows 10/11
    std::cout << "\x1B[2J\x1B[H";
}

static void drawCentered(int row, const std::string& text) {
    CONSOLE_SCREEN_BUFFER_INFO info{};
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    GetConsoleScreenBufferInfo(hOut, &info);
    int width = info.srWindow.Right - info.srWindow.Left + 1;
    int col = (width - (int)text.size())/2;
    if (col < 0) col = 0;
    COORD pos{(SHORT)col,(SHORT)row};
    SetConsoleCursorPosition(hOut, pos);
    std::cout << text;
}

static void drawButton(RECT r, const std::string& label, bool highlighted=false) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    // simple “[ label ]” centered in rect
    int w = r.right - r.left + 1;
    std::string text = std::string("[ ") + label + " ]";
    int pad = (w - (int)text.size());
    if (pad < 0) pad = 0;
    int leftPad = pad/2;
    std::string line(leftPad, ' ');
    line += text;

    // move cursor to top-left of rect
    COORD pos{(SHORT)r.left,(SHORT)r.top};
    SetConsoleCursorPosition(hOut, pos);

    if (highlighted) {
        // invert colors
        std::cout << "\x1B[7m" << line << "\x1B[0m";
    } else {
        std::cout << line;
    }
}

bool runMenu() {
    HANDLE hIn  = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);

    // Enable mouse input and disable line-buffered input
    DWORD oldMode = 0;
    GetConsoleMode(hIn, &oldMode);
    DWORD newMode = oldMode | ENABLE_EXTENDED_FLAGS;
    SetConsoleMode(hIn, newMode);
    GetConsoleMode(hIn, &newMode);
    newMode &= ~ENABLE_QUICK_EDIT_MODE; // disable selection
    newMode |= (ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);
    SetConsoleMode(hIn, newMode);

    clear();
    drawCentered(3, "=== Goblin Chase ===");
    drawCentered(5, "Click a button or use arrow keys + Enter");

    // Figure out some centered button rectangles
    CONSOLE_SCREEN_BUFFER_INFO info{};
    GetConsoleScreenBufferInfo(hOut, &info);
    int width  = info.srWindow.Right - info.srWindow.Left + 1;
    int center = width / 2;

    int btnW = 16;
    int row  = 8;
    RECT playBtn{ center - btnW - 2, row, center - 2, row }; // same row, side-by-side
    RECT quitBtn{ center + 2, row, center + 2 + btnW, row };

    // initial draw
    drawButton(playBtn, "Play");
    drawButton(quitBtn, "Quit");

    // simple keyboard selection toggle
    int selected = 0; // 0=Play, 1=Quit
    auto redraw = [&](){
        drawButton(playBtn, "Play", selected==0);
        drawButton(quitBtn, "Quit", selected==1);
        // move cursor below
        COORD pos{0,(SHORT)(row+2)};
        SetConsoleCursorPosition(hOut, pos);
        std::cout.flush();
    };
    redraw();

    // Input loop
    INPUT_RECORD rec{};
    DWORD read = 0;
    while (true) {
        if (!ReadConsoleInput(hIn, &rec, 1, &read)) continue;

        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            auto vk = rec.Event.KeyEvent.wVirtualKeyCode;
            if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_TAB) {
                selected = 1 - selected; // toggle
                redraw();
            } else if (vk == VK_RETURN) {
                // Play if 0, Quit if 1
                SetConsoleMode(hIn, oldMode);
                return selected == 0;
            } else if (vk == VK_ESCAPE) {
                SetConsoleMode(hIn, oldMode);
                return false;
            }
        }
        else if (rec.EventType == MOUSE_EVENT) {
            auto me = rec.Event.MouseEvent;
            // Only react on left button press
            if (me.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) {
                int mx = me.dwMousePosition.X;
                int my = me.dwMousePosition.Y;

                auto inside = [&](RECT r){
                    return my == r.top && mx >= r.left && mx <= r.right;
                };

                if (inside(playBtn)) {
                    SetConsoleMode(hIn, oldMode);
                    return true;
                }
                if (inside(quitBtn)) {
                    SetConsoleMode(hIn, oldMode);
                    return false;
                }
            } else if (me.dwEventFlags == MOUSE_MOVED) {
                int mx = me.dwMousePosition.X;
                int my = me.dwMousePosition.Y;
                bool overPlay = (my == playBtn.top && mx >= playBtn.left && mx <= playBtn.right);
                bool overQuit = (my == quitBtn.top && mx >= quitBtn.left && mx <= quitBtn.right);
                int newSel = overQuit ? 1 : (overPlay ? 0 : selected);
                if (newSel != selected) {
                    selected = newSel;
                    redraw();
                }
            }
        }
    }
}
