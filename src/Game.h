#pragma once
#include <vector>
#include <string>
#include <random>
#include <optional>

struct Vec2 {
    int x{};
    int y{};
    bool operator==(const Vec2& o) const { return x==o.x && y==o.y; }
};

class Game {
public:
    Game(int w, int h, int goblins, unsigned seed = std::random_device{}());
    void run();

private:
    int width;
    int height;
    std::vector<std::string> grid; // render buffer
    Vec2 player{};
    Vec2 exitPos{};
    std::vector<Vec2> walls;
    std::vector<Vec2> enemies;

    std::mt19937 rng;

    void buildMap();
    void placeEntities(int goblins);
    void draw() const;
    void clearScreen() const;
    void render() const;
    void waitForEnter() const;

    // turn flow
    bool handlePlayerTurn(char cmd);
    void enemiesTurn();

    // helpers
    static Vec2 dirFromCmd(char cmd);
    bool passable(const Vec2& p) const;
    bool inBounds(const Vec2& p) const;
    bool occupiedByWall(const Vec2& p) const;
    bool occupiedByEnemy(const Vec2& p) const;
    bool occupied(const Vec2& p) const;

    // path-ish step toward target
    static int manhattan(const Vec2& a, const Vec2& b);
    Vec2 stepToward(const Vec2& from, const Vec2& to) const;
};
