#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>   // <-- for std::this_thread::sleep_for
#include <cmath>
#include <cstdlib>

#ifdef _WIN32
#define NOMINMAX    // <-- prevents Windows macros min/max from clobbering std::min/max
#include <windows.h>
#ifdef _WIN32
#pragma comment(lib, "User32.lib")
#endif
#endif

struct Vec2 { float x{}, y{}; };

static const int SCREEN_W = 100;
static const int SCREEN_H = 28;   // keep a couple rows spare
static const int GROUND_Y = SCREEN_H - 4;
static const float GRAV = 75.0f;  // pixels/second^2 (console "pixels")
static const float MOVE_SPEED = 35.0f; // horiz
static const float JUMP_V = 32.0f;
static const float SCROLL_SPEED = 22.0f;

struct Obstacle {
    float x; // world x (left edge)
    int y, w, h; // top-left in screen coords baseline (y relative to screen)
};

static void enableAnsiOnWindows() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD mode = 0;
    if (!GetConsoleMode(h, &mode)) return;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(h, mode);
    // speed up input (no line buffering)
    HANDLE hin = GetStdHandle(STD_INPUT_HANDLE);
    DWORD inMode = 0;
    GetConsoleMode(hin, &inMode);
    inMode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
    SetConsoleMode(hin, inMode);
#endif
}

static bool keyDown(int vk) {
#ifdef _WIN32
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
#else
    return false;
#endif
}

static void sleep_ms(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

static void clearAndHome() {
    // cheap partial clear: move cursor to home and overwrite whole buffer
    std::cout << "\x1B[H";
}

int main() {
    enableAnsiOnWindows();

    // Hide cursor
    std::cout << "\x1B[?25l";
    // Clear screen once and set a fixed viewport size worth of lines
    std::cout << "\x1B[2J\x1B[H";

    std::vector<std::string> buf(SCREEN_H, std::string(SCREEN_W, ' '));

    // Player
    Vec2 player{ 20.0f, (float)(GROUND_Y - 2) }; // center-ish
    Vec2 vel{ 0.0f, 0.0f };
    float wheelAngle = 0.0f; // radians
    float worldXOffset = 0.0f; // increases to make world scroll left

    // Obstacles (world x, screen y, width, height)
    std::vector<Obstacle> obs;
    {
        // simple pattern of boxes/platforms
        float x = 70.0f;
        for (int i = 0; i < 20; ++i) {
            int h = 2 + (i % 3);           // 2..4 tall
            int w = 6 + (i % 4) * 2;       // 6..12 wide
            int y = GROUND_Y - h + 1;
            obs.push_back({x, y, w, h});
            x += 28.0f; // spacing
        }
    }

    // timing
    auto t0 = std::chrono::high_resolution_clock::now();
    bool running = true;

    while (running) {
        auto t1 = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(t1 - t0).count();
        if (dt > 0.05f) dt = 0.05f; // clamp to avoid big steps
        t0 = t1;

        // --- input ---
        float ax = 0.0f;
#ifdef _WIN32
        if (keyDown(VK_LEFT))  ax -= MOVE_SPEED;
        if (keyDown(VK_RIGHT)) ax += MOVE_SPEED;
        if (keyDown(VK_ESCAPE)) running = false;
        if (keyDown(VK_SPACE)) {
            // jump if on ground (simple check)
            if (player.y >= (float)(GROUND_Y - 2) - 0.01f) {
                vel.y = -JUMP_V;
            }
        }
#endif

        // --- physics ---
        // horizontal velocity directly from input (arcade feel)
        vel.x = ax * 0.015f; // small scaling so taps matter but don't rocket

        // gravity
        vel.y += GRAV * dt;

        // integrate
        player.x += vel.x * dt;
        player.y += vel.y * dt;

        // floor collision
        if (player.y > (float)(GROUND_Y - 2)) {
            player.y = (float)(GROUND_Y - 2);
            vel.y = 0.0f;
        }

        // world scrolls left as time passes or when you move right
        worldXOffset += SCROLL_SPEED * dt;

        // simple obstacle collision: treat player as a 2x2 disc AABB
        auto collides = [&](const Obstacle& o)->bool {
            // Convert obstacle world x to screen space
            float sx = o.x - worldXOffset;
            if (sx + o.w < 0 || sx >= SCREEN_W) return false;
            // Player AABB
            int px0 = (int)std::floor(player.x - 1.0f);
            int py0 = (int)std::floor(player.y - 1.0f);
            int px1 = px0 + 2;
            int py1 = py0 + 2;
            // Obstacle AABB
            int ox0 = (int)std::floor(sx);
            int oy0 = o.y;
            int ox1 = ox0 + o.w - 1;
            int oy1 = o.y + o.h - 1;

            bool sep = (px1 < ox0) || (px0 > ox1) || (py1 < oy0) || (py0 > oy1);
            return !sep;
        };

        // resolve collisions (basic: push player up if intersecting)
        for (const auto& o : obs) {
            if (collides(o)) {
                // If falling, land on top
                if (vel.y > 0) {
                    player.y = (float)o.y - 2.0f;
                    vel.y = 0.0f;
                } else {
                    // bump head
                    player.y = (float)o.y + o.h + 2.0f;
                    vel.y = 0.0f;
                }
            }
        }

        // wheel spin (based on horizontal movement relative to ground)
        wheelAngle += (vel.x - SCROLL_SPEED) * dt * 0.25f; // scale for visible spin

        // --- render ---
        // clear buffer
        for (int y = 0; y < SCREEN_H; ++y) {
            std::fill(buf[y].begin(), buf[y].end(), ' ');
        }

        // ground
        for (int x = 0; x < SCREEN_W; ++x) buf[GROUND_Y][x] = '=';

        // obstacles
        for (const auto& o : obs) {
            int sx = (int)std::round(o.x - worldXOffset);
            if (sx >= SCREEN_W || sx + o.w < 0) continue;
            int x0 = std::max(0, sx);
            int x1 = std::min(SCREEN_W - 1, sx + o.w - 1);
            int y0 = std::max(0, o.y);
            int y1 = std::min(SCREEN_H - 1, o.y + o.h - 1);
            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) {
                    buf[y][x] = '#';
                }
            }
        }

        // player circle 3x3 with inner spinner char to show rolling
        int cx = (int)std::round(player.x);
        int cy = (int)std::round(player.y);
        const char spinner[4] = {'|','/','-','\\'};
        int si = (int)((wheelAngle * 8.0f)) & 3;

        auto put = [&](int x, int y, char c) {
            if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) buf[y][x] = c;
        };

        // crude circle outline
        put(cx - 1, cy,     'o');
        put(cx + 1, cy,     'o');
        put(cx,     cy - 1, 'o');
        put(cx,     cy + 1, 'o');
        put(cx,     cy,     spinner[si]); // inner “rotation”

        // HUD
        std::string hud = "SideScroller: \x1B[1mLeft/Right\x1B[0m move, \x1B[1mSpace\x1B[0m jump, Esc quit";
        for (int i = 0; i < (int)hud.size() && i < SCREEN_W; ++i) buf[0][i] = hud[i];

        // draw
        clearAndHome();
        for (int y = 0; y < SCREEN_H; ++y) {
            std::cout.write(buf[y].data(), buf[y].size());
            std::cout << '\n';
        }
        std::cout.flush();

        // frame cap ~60 fps
        sleep_ms(16);
    }

    // Show cursor again
    std::cout << "\x1B[?25h";
    return 0;
}
