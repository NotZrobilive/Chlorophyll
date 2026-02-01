#include "Game.h"

Game* game = nullptr;

int main(int argc, char* argv[]) {
    
    game = new Game();

    // Initialize the engine with position (CENTERED) and size (800x600)
    game->init("Chlorophyll Engine", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, false);

    while (game->running()) {
        game->handleEvents();
        game->update();
        game->render();
    }

    game->clean();
    
    return 0;
}