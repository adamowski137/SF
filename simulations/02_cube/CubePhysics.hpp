#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <string>

enum class CubeSimPreset {
    RegularPrecession = 0,
    PhysicalPendulum = 1,
    SleepingTop = 2
};

class CubePhysics {
public:
    // --- Wymiary i gęstość sześcianu ---
    float a = 1.0f; // długość boku sześcianu (m)
    float rho = 500.0f; // gęstość (kg / m^3)

    // Pochodne właściwości fizyczne (aktualizowane automatycznie)
    float mass = 500.0f; // M = rho * a^3 (kg)
    glm::vec3 r_cm{ 0.0f, 0.8660254f, 0.0f }; // środek masy we współrzędnych ciała (0, a*sqrt(3)/2, 0)
    glm::mat3 I{ 1.0f }; // tensor bezwładności 3x3 względem narożnika
    glm::mat3 invI{ 1.0f }; // odwrotny tensor bezwładności

    // --- Grawitacja ---
    bool gravityEnabled = true;
    float gValue = 9.81f; // m/s^2
    glm::vec3 gravityDir{ 0.0f, -1.0f, 0.0f }; // znormalizowany kierunek grawitacji w przestrzeni świata

    // --- Ustawienia warunków początkowych (Krok 1.3) ---
    float initThetaDeg = 30.0f;  // biegunowe odchylenie przekątnej od pionu (stopnie)
    float initPhiDeg = 0.0f;    // kąt azymutalny pochylenia w płaszczyźnie poziomej (stopnie)
    float initPsiDeg = 0.0f;    // kąt obrotu wokół przekątnej (stopnie)
    float initOmegaDiag = 5.0f;  // prędkość kątowa wokół przekątnej (rad/s)
    float initOmegaPerp = 0.0f;  // poprzeczna prędkość kątowa (rad/s, dla nutacji)

    // --- Stan symulacji ---
    float t = 0.0f;
    glm::quat Q{ 1.0f, 0.0f, 0.0f, 0.0f }; // kwaternion orientacji (ciało -> świat)
    glm::vec3 W{ 0.0f, 0.0f, 0.0f };      // prędkość kątowa w układzie ciała (rad/s)

    // Sterowanie przebiegiem symulacji
    bool isRunning = true;
    float simTimeSpeed = 1.0f;
    float delta = 0.001f; // krok czasowy RK4 (s)
    int maxSubStepsPerFrame = 200;

    // --- Trajektoria wolnego końca przekątnej (Krok 1.1 i 1.3) ---
    int trajectoryLengthN = 1000; // maksymalna liczba przechowywanych punktów
    std::vector<glm::vec3> trajectory; // pozycje czubka w przestrzeni świata

public:
    CubePhysics();

    void reset();
    void step();
    void update(float realDt);

    // Aktualizacja długości boku i gęstości z ponownym obliczeniem tensora bezwładności
    void setSideLength(float newA);
    void setDimensions(float newA);
    void setDensity(float newRho);
    void updateInertiaTensor();

    // Konfiguracja orientacji i prędkości kątowej
    void setInitialConditions(float thetaDeg, float phiDeg, float omegaDiag, float psiDeg = 0.0f, float omegaPerp = 0.0f);
    void applyOrientationFromDiagonal(float thetaDeg, float phiDeg, float psiDeg = 0.0f);
    void applyAngularVelocityAroundDiagonal(float omegaDiag, float omegaPerp = 0.0f);

    // Ustawienia predefiniowane
    void loadPreset(CubeSimPreset preset);

    // Zapytania
    glm::vec3 getTipWorldPosition() const;
    glm::vec3 getDiagonalBody() const;
    glm::vec3 getDiagonalUnitBody() const;
    glm::vec3 getDiagonalWorld() const;

    void clearTrajectory();

private:
    float timeAccumulator = 0.0f;

    struct Derivative {
        glm::quat dQ;
        glm::vec3 dW;
    };

    Derivative evaluateDerivative(const glm::quat& qState, const glm::vec3& wState) const;
};
