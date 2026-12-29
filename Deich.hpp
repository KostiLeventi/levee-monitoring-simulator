#pragma once
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <vector>
#include <cmath>

struct Moisture;

struct Electrodes {
    std::vector<glm::vec2> positions = {
        { 0.6f,  0.0f},     // Krone
        { 0.85f, -0.25f}    // Landseite
    };
    GLuint vao = 0;
    GLuint vbo = 0;
    int count = 0;
    float voltage = 12.0f;
    float resistance = 0.0f;       // aktueller Widerstand in Ohm
    float dryResistance = 0.0f;    // Vergleichswert vom Start (trocken)
    int status = 0;                // 0 = trocken, 1 = Warnung, 2 = Alarm

    void measure(const Moisture& m);
    float getCurrent() const;
    void setup();
    float getDistance() const;
    void draw() const;
};

struct Sea {
    glm::vec2 pos = {-1.0f, -0.5f};
    float width = 1.5f;
    float level = 0.4f;               // Wasserhöhe
    

    GLuint vao = 0;
    GLuint vbo = 0;
    
    void update();
    void setup();
    void draw() const;
};

struct Levee {
    GLuint vbo = 0;
    GLuint vao = 0;

    void setup();
    void draw() const;
};

struct Moisture {
    static const int NX = 75;
    static const int NY = 25;
    float cell = 0.02f;                              // Kästchengröße
    std::vector<float> s = std::vector<float>(NX * NY, 0.0f);
    float timer = 0.0f;
    GLuint vao = 0;
    GLuint vbo = 0;
    float thickness = 0.07f;    // Dicke der Dichtung
    float limit = 45.0f;        // hält so viel kPa aus
    std::vector<char> broken = std::vector<char>(NX * NY, 0);
    float at(glm::vec2 p) const;

    bool isSeal(int i, int j) const;
    bool open(int i, int j) const;
    void drawSeal() const;
    void setup();
    bool inside(int i, int j) const;
    void update(float dt, const Sea& sea);
    void draw(float threshold) const;
};

