#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <array>
#include <vector>

class JellyPhysics {
public:
    static constexpr int N = 4;              // punkty kontrolne na krawędź
    static constexpr int COUNT = N * N * N;  // 64 masy
    static constexpr float a = 1.0f;         // długość krawędzi sześcianu

    struct Spring { int i, j; float l0; };   // l0 = długość spoczynkowa

    float m = 1.0f;            // masa pojedynczego punktu kontrolnego
    float c1 = 50.0f;          // sztywność sprężyn między masami
    float k = 0.5f;            // tłumienie lepkie
    float c2 = 20.0f;          // sztywność sprężyn narożnik <-> ramka
    float disturbance = 3.0f;  // maksymalna wartość losowych prędkości początkowych
    float mu = 0.5f;           // współczynnik odbicia: |v_n| po = mu * |v_n| przed
    const glm::vec3 boxHalf{ 2.0f, 1.5f, 2.0f }; // połowy wymiarów pudełka ograniczającego (wyśrodkowanego w początku układu)

    // --- Ramka sterująca (sztywny sześcian o krawędzi a) ---
    glm::vec3 framePos{ 0.0f };
    glm::quat frameRot{ 1.0f, 0.0f, 0.0f, 0.0f };

    // --- Stan ---
    std::array<glm::vec3, COUNT> p{}, v{};  // pozycje i prędkości
    std::vector<Spring> springs;           // najpierw sprężyny krawędziowe, potem przekątne ścian
    int edgeSpringCount = 0;
    float t = 0.0f;

    // Sterowanie przebiegiem symulacji
    bool isRunning = true;
    float simTimeSpeed = 1.0f;
    float delta = 0.001f; // krok całkowania (s)
    int maxSubStepsPerFrame = 200;

public:
    JellyPhysics();

    void reset();     // stan równowagi, ramka wraca do początku układu
    void disturb();   // dodaj losowe prędkości wszystkim masom
    void step();
    void update(float realDt);

    static int idx(int i, int j, int k);
    // Indeks punktu kontrolnego w narożniku ramki n (bity n = narożnik w x, y, z)
    static int cornerIndex(int n);
    static glm::ivec3 cornerCoords(int n); // (i, j, k) narożnika ramki n

    glm::vec3 restPoint(int i, int j, int k) const; // położenie równowagi P_ijk w ramce
    std::array<glm::vec3, 8> frameCorners() const;

private:
    float timeAccumulator = 0.0f;

    void buildSprings();
    void collide(glm::vec3& pos, glm::vec3& vel) const;
};
