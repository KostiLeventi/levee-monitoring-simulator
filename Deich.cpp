#include "Deich.hpp"
#include <vector>
#include <cmath>

// ---------- Hilfsfunktionen ----------

// Gibt die kleinere der beiden Zahlen zurück
static float smaller(float a, float b) {
    if (a < b) return a;
    return b;
}

// Legt VAO und VBO an: je 2 floats sind ein Punkt (x, y)
static void createBuffers(GLuint& vao, GLuint& vbo) {
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
}

// Kopiert Punkte auf die Grafikkarte
static void upload(GLuint vbo, const std::vector<float>& v) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_DYNAMIC_DRAW);
}

// Hängt ein Rechteck (2 Dreiecke) an die Liste an
static void addRect(std::vector<float>& v, float left, float right, float bottom, float top) {
    v.insert(v.end(), {
        left, bottom,   right, bottom,   right, top,
        left, bottom,   right, top,      left, top
    });
}

// Höhe der Deichoberfläche an der Stelle x
static float surface(float x) {
    if (x < -0.5f || x > 1.0f) return -0.5f;
    if (x < 0.5f) return -0.5f + (x + 0.5f) * 0.5f;    // Meerseite
    if (x < 0.7f) return 0.0f;                         // Krone
    return -(x - 0.7f) / 0.3f * 0.5f;                  // Landseite
}

// ---------- Meer ----------

void Sea::setup() {
    createBuffers(vao, vbo);
    update();
}

// Passt das Meer an den Wasserstand an
void Sea::update() {
    std::vector<float> v;
    addRect(v, pos.x, pos.x + width, pos.y, pos.y + level);
    upload(vbo, v);
}

void Sea::draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// ---------- Deich ----------

void Levee::setup() {
    std::vector<float> v = {
        -0.5f, -0.5f,   // Dreieck 1
         1.0f, -0.5f,
         0.7f,  0.0f,

        -0.5f, -0.5f,   // Dreieck 2
         0.7f,  0.0f,
         0.5f,  0.0f
    };
    createBuffers(vao, vbo);
    upload(vbo, v);
}

void Levee::draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// ---------- Elektroden ----------

void Electrodes::setup() {
    std::vector<float> v;
    for (const glm::vec2& p : positions) {
        addRect(v, p.x - 0.01f, p.x + 0.01f, p.y - 0.08f, p.y + 0.03f);
    }
    count = static_cast<int>(v.size() / 2);
    createBuffers(vao, vbo);
    upload(vbo, v);
}

void Electrodes::draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, count);
}

float Electrodes::getDistance() const {
    float dx = positions[1].x - positions[0].x;
    float dy = positions[1].y - positions[0].y;
    return std::sqrt(dx * dx + dy * dy);
}

// ---------- Wasser im Deich ----------

void Moisture::setup() {
    createBuffers(vao, vbo);
}

// Liegt das Kästchen im Deich?
bool Moisture::inside(int i, int j) const {
    if (i < 0 || i >= NX || j < 0 || j >= NY) return false;
    float left = -0.5f + i * cell;
    float top  = -0.5f + (j + 1) * cell;
    return smaller(surface(left), surface(left + cell)) >= top - 0.001f;
}

// Gehört das Kästchen zur Dichtung?
bool Moisture::isSeal(int i, int j) const {
    if (!inside(i, j)) return false;
    float x = -0.5f + (i + 0.5f) * cell;
    float y = -0.5f + (j + 0.5f) * cell;
    return x < 0.5f && surface(x) - y < thickness;
}

// Kann hier Wasser durch?
bool Moisture::open(int i, int j) const {
    if (!inside(i, j)) return false;
    return !isSeal(i, j) || broken[j * NX + i];
}

void Moisture::update(float dt, const Sea& sea) {
    float water = sea.pos.y + sea.level;
    timer += smaller(dt, 0.1f);

    while (timer >= 0.005f) {
        timer -= 0.005f;
        std::vector<float> next = s;

        for (int j = 0; j < NY; j++) {
            for (int i = 0; i < NX; i++) {
                int me = j * NX + i;
                float x = -0.5f + (i + 0.5f) * cell;
                float y = -0.5f + (j + 0.5f) * cell;

                // Zu viel Druck: Dichtung bricht
                float pressure = 98.1f * (water - y);    // kPa
                if (isSeal(i, j)) {
                    // Neben einem Riss hält die Dichtung nur noch 70 %
                    bool crack = (isSeal(i - 1, j) && broken[me - 1])
                              || (isSeal(i + 1, j) && broken[me + 1])
                              || (isSeal(i, j - 1) && broken[me - NX])
                              || (isSeal(i, j + 1) && broken[me + NX]);
                    float strength = crack ? 0.7f * limit : limit;
                    if (pressure > strength) broken[me] = 1;
                }

                if (!open(i, j)) continue;

                // Berührt das Meer: immer nass
                bool edge = !inside(i - 1, j) || !inside(i, j + 1);
                if (edge && x < 0.5f && y < water) {
                    next[me] = 1.0f;
                    continue;
                }

                // Austausch mit den 4 Nachbarn
                float sum = 0.0f;
                if (open(i - 1, j)) sum += s[me - 1]  - s[me];
                if (open(i + 1, j)) sum += s[me + 1]  - s[me];
                if (open(i, j - 1)) sum += s[me - NX] - s[me];
                if (open(i, j + 1)) sum += s[me + NX] - s[me];
                next[me] = s[me] + 0.2f * sum;    // größer = durchlässiger, höchstens 0.25
            }
        }
        s = next;
    }
}

// Zeichnet alle Kästchen, die nasser als threshold sind
void Moisture::draw(float threshold) const {
    std::vector<float> v;
    for (int j = 0; j < NY; j++) {
        for (int i = 0; i < NX; i++) {
            if (!inside(i, j) || s[j * NX + i] < threshold) continue;
            float left = -0.5f + i * cell;
            float bottom = -0.5f + j * cell;
            addRect(v, left, left + cell, bottom, bottom + cell);
        }
    }
    glBindVertexArray(vao);
    upload(vbo, v);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<int>(v.size() / 2));
}

// Zeichnet die Teile der Dichtung, die noch halten
void Moisture::drawSeal() const {
    std::vector<float> v;
    for (int j = 0; j < NY; j++) {
        for (int i = 0; i < NX; i++) {
            if (!isSeal(i, j) || broken[j * NX + i]) continue;
            float left = -0.5f + i * cell;
            float bottom = -0.5f + j * cell;
            addRect(v, left, left + cell, bottom, bottom + cell);
        }
    }
    glBindVertexArray(vao);
    upload(vbo, v);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<int>(v.size() / 2));
}

// Wie nass ist es an der Stelle p?
float Moisture::at(glm::vec2 p) const {
    int i = static_cast<int>((p.x + 0.5f) / cell);
    int j = static_cast<int>((p.y + 0.5f) / cell);
    if (!inside(i, j)) return 0.0f;
    return s[j * NX + i];
}

void Electrodes::measure(const Moisture& m) {
    // Von Spitze zu Spitze, 0.08 unter der Oberfläche
    glm::vec2 a = positions[0] - glm::vec2(0.0f, 0.08f);
    glm::vec2 b = positions[1] - glm::vec2(0.0f, 0.08f);

    const int steps = 50;
    float sum = 0.0f;
    for (int k = 0; k < steps; k++) {
        glm::vec2 p = a + (b - a) * ((k + 0.5f) / steps);
        float wet = 0.1f + 0.9f * m.at(p);    // ganz trocken ist Boden nie
        sum += 20.0f / (wet * wet);           // nasser = leitet besser
    }
    float meters = getDistance() * 10.0f;     // 1 Einheit = 10 m
    resistance = sum / steps * meters;

    if (dryResistance == 0.0f) dryResistance = resistance;    // erste Messung

    float ratio = resistance / dryResistance;
    if (ratio < 0.1f)      status = 2;
    else if (ratio < 0.5f) status = 1;
    else                   status = 0;
}

// Stromstärke in Milliampere: I = U / R
float Electrodes::getCurrent() const {
    return voltage / resistance * 1000.0f;
}