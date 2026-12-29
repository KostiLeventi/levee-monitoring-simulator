#include "Engine.hpp"
#include <iostream>
#include <string>

bool Engine::start () {
    if (!glfwInit()){
        std::cerr << "glfwInit did not Load!" << std::endl;
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(width, height, "Deich-Simulator", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create Window!" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "OpenGL-Funktionen did not load!" << std::endl;
        glfwTerminate();
        return false;
    }

    // Deich-Elemente
    shader.setup();
    sea.setup();
    levee.setup();
    electrodes.setup();
    std::cout << "Abstand: " << electrodes.getDistance() << std::endl;
    moisture.setup();

    return true;
}

void Engine::run() {
    double last = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = static_cast<float>(now - last);    // Sekunden seit dem letzten Bild
        last = now;

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)   sea.level += 0.05f * dt;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) sea.level -= 0.05f * dt;
        if (sea.level > 0.5f) sea.level = 0.5f;    // Deichkrone
        if (sea.level < 0.0f) sea.level = 0.0f;
        sea.update();

        moisture.update(dt, sea);

        int before = electrodes.status;
        electrodes.measure(moisture);
        if (electrodes.status != before) {
            const char* names[] = { "trocken", "WARNUNG: feucht", "ALARM: Wasser eingedrungen" };
            std::cout << names[electrodes.status] << " nach " << now << " s, "
                      << electrodes.resistance << " Ohm" << std::endl;
        }

        std::string title = "Deich-Simulator | "
                          + std::to_string(static_cast<int>(electrodes.resistance)) + " Ohm";
        if (electrodes.status == 1) title += " | WARNUNG";
        if (electrodes.status == 2) title += " | ALARM";
        glfwSetWindowTitle(window, title.c_str());

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        shader.setColor(0.2f, 0.5f, 0.8f);      // Meer
        sea.draw();

        shader.setColor(0.5f, 0.5f, 0.5f);      // Deich
        levee.draw();

        shader.setColor(0.45f, 0.48f, 0.55f);   // feucht
        moisture.draw(0.2f);
        shader.setColor(0.33f, 0.42f, 0.58f);   // nass
        moisture.draw(0.5f);
        shader.setColor(0.18f, 0.34f, 0.62f);   // sehr nass
        moisture.draw(0.8f);

        shader.setColor(0.35f, 0.22f, 0.12f);   // Dichtung: Braun wie Ton
        moisture.drawSeal();

        if (electrodes.status == 0)      shader.setColor(0.72f, 0.45f, 0.20f);   // Kupfer
        else if (electrodes.status == 1) shader.setColor(1.0f, 0.8f, 0.1f);      // Gelb
        else                             shader.setColor(1.0f, 0.1f, 0.1f);      // Rot
        electrodes.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

void Engine::end () {

    glfwTerminate();

}