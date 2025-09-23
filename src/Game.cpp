#include "Game.h"
#include <iostream>
#include <algorithm>
#include <chrono>
#include <thread>
#include <unordered_set>
#include <cctype>

Game::Game(int w, int h, int goblins, unsigned seed)
: width(w), height(h), grid(h, std::string(w, '.')), rng(seed) {
    buildMap();
    placeEntities(goblins);
}

void Game::run() {
    bool running = true;
    while (running) {
        clearScreen();
        render();
        std::cout << "\nMove (W/A/S/D) then Enter   —   Reach 'E' to win. Avoid 'g'.\n> ";
        char cmd{};
        if (!(std::cin >> cmd)) return;
        cmd = static_cast<char>(std::tolower(cmd));

        running = handlePlayerTurn(cmd);
        if (!running) break;
        enemiesTurn();

        if (player == exitPos) {
            clearScreen();
            render();
            std::cout << "\nYou reached the exit. You WIN! 🎉\n";
            waitForEnter();
            break;
        }
        if (occupiedByEnemy(player)) {
            clearScreen();
            render();
            std::cout << "\nA goblin caught you. Game Over 💀\n";
            waitForEnter();
            break;
        }
    }
}

void Game::buildMap() {
    // outer walls
    for (int y=0; y<height; ++y) {
        for (int x=0; x<width; ++x) {
            if (y==0 || y==height-1 || x==0 || x==width-1) grid[y][x]='#';
            else grid[y][x]='.';
        }
    }
    // a few internal walls (simple pattern)
    for (int x=3; x<width-3; x+=5) {
        for (int y=2; y<height-2; ++y) {
            if (y%3==0) {
                grid[y][x] = '#';
                walls.push_back({x,y});
            }
        }
    }
}

void Game::placeEntities(int goblins) {
    // player start
    player = {1,1};
    // exit
    exitPos = {width-2, height-2};

    // enemies
    std::uniform_int_distribution<int> dx(1, width-2), dy(1, height-2);
    while ((int)enemies.size() < goblins) {
        Vec2 p{dx(rng), dy(rng)};
        if (p == player || p == exitPos) continue;
        if (!occupied(p) && passable(p)) enemies.push_back(p);
    }
}

void Game::draw() const {
    // base map
    for (int y=0; y<height; ++y) {
        for (int x=0; x<width; ++x) {
            std::cout << grid[y][x];
        }
        std::cout << '\n';
    }
}

void Game::clearScreen() const {
#ifdef _WIN32
    std::system("cls");
#else
    std::cout << "\x1B[2J\x1B[H";
#endif
}

void Game::render() const {
    // draw with overlays
    std::vector<std::string> buf = grid;
    buf[exitPos.y][exitPos.x] = 'E';
    buf[player.y][player.x] = '@';
    for (auto &e : enemies) buf[e.y][e.x] = 'g';

    for (int y=0; y<height; ++y) {
        for (int x=0; x<width; ++x) {
            std::cout << buf[y][x];
        }
        std::cout << '\n';
    }
}

void Game::waitForEnter() const {
    std::cout << "\nPress Enter to quit...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

bool Game::handlePlayerTurn(char cmd) {
    if (cmd=='q') return false;
    Vec2 d = dirFromCmd(cmd);
    Vec2 next{player.x + d.x, player.y + d.y};
    if (inBounds(next) && passable(next) && !occupiedByEnemy(next)) {
        player = next;
    }
    return true;
}

void Game::enemiesTurn() {
    std::vector<Vec2> nexts;
    nexts.reserve(enemies.size());
    for (auto &e : enemies) {
        auto step = stepToward(e, player);
        Vec2 to{e.x + step.x, e.y + step.y};
        if (inBounds(to) && passable(to)) {
            // avoid enemies stacking by naive check
            bool free = true;
            for (auto &n : nexts) if (n == to) { free=false; break; }
            if (free) e = to;
        }
    }
}

Vec2 Game::dirFromCmd(char cmd) {
    switch (cmd) {
        case 'w': return {0,-1};
        case 's': return {0, 1};
        case 'a': return {-1,0};
        case 'd': return { 1,0};
        default:  return {0,0};
    }
}

bool Game::passable(const Vec2& p) const { return !occupiedByWall(p); }
bool Game::inBounds(const Vec2& p) const { return p.x>=0 && p.y>=0 && p.x<width && p.y<height; }

bool Game::occupiedByWall(const Vec2& p) const {
    if (grid[p.y][p.x] == '#') return true;
    return false;
}

bool Game::occupiedByEnemy(const Vec2& p) const {
    return std::any_of(enemies.begin(), enemies.end(), [&](const Vec2& e){ return e==p; });
}

bool Game::occupied(const Vec2& p) const {
    return occupiedByWall(p) || occupiedByEnemy(p) || p==player;
}

int Game::manhattan(const Vec2& a, const Vec2& b) {
    return std::abs(a.x-b.x) + std::abs(a.y-b.y);
}

Vec2 Game::stepToward(const Vec2& from, const Vec2& to) const {
    // greedy step reducing Manhattan distance
    Vec2 best{0,0};
    int bestDist = manhattan(from, to);
    const Vec2 dirs[4] = {{1,0},{-1,0},{0,1},{0,-1}};
    for (auto d : dirs) {
        Vec2 n{from.x + d.x, from.y + d.y};
        if (!inBounds(n) || !passable(n)) continue;
        int dist = manhattan(n, to);
        if (dist < bestDist) {
            bestDist = dist;
            best = d;
        }
    }
    return best;
}
