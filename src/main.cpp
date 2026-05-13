#include "App.h"

#include <SDL3/SDL_main.h>

int main(int, char**) {
    furberus::App app;
    if (!app.init()) return 1;
    return app.run();
}
