#include <cstdlib>
#include <iostream>
#include <random>

#include "hummurabi_game.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::ios::sync_with_stdio(false);

    unsigned seed = std::random_device{}();
    if (argc > 1) {
        seed = static_cast<unsigned>(std::strtoul(argv[1], nullptr, 10));
    }

    hammurabi::Game game(std::cin, std::cout, seed);
    return game.Run();
}
