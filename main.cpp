#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cstdint>
#include <vector>
#include "Engine.hpp"

int main() {

    Engine engine;
    if (!engine.start()) {
        std::cerr << "Engine did not start!" << std::endl;
        return 1;
    }
    engine.run();
    engine.end();
    return 0;
}