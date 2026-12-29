#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Deich.hpp"
#include "Shader.hpp"

struct Engine {
    GLFWwindow* window = nullptr;
    int width = 1280;
    int height = 720;
    Sea sea;
    Levee levee;
    Shader shader;
    Electrodes electrodes;
    Moisture moisture;

    bool start();
    void run();
    void end();
};

