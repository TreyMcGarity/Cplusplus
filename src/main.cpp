#include "Game.h"
#include "Menu.h"

int main() {
    if (!runMenu()) {
        return 0; // user clicked Quit/ESC
    }
    Game g(20, 12, 6);
    g.run();
    return 0;
}
