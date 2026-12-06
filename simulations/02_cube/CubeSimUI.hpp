#pragma once
#include "core/UI.hpp"
#include "CubePhysics.hpp"
#include <glm/glm.hpp>
#include <memory>

class Camera;

struct CubeVisualSettings {
    bool showCube = true;
    bool showDiagonal = true;
    bool showTrajectory = true;
    bool showGravityVector = true;
    bool showPerpendicularPlane = true;
    bool showMarkers = true;

    glm::vec4 cubeColor{ 0.95f, 0.55f, 0.15f, 0.90f };      // ciepły bursztynowy
    glm::vec4 diagonalColor{ 1.00f, 0.88f, 0.05f, 1.0f };   // jasnozłoty
    glm::vec4 trajectoryColor{ 0.00f, 0.85f, 1.00f, 1.0f }; // cyjan
    glm::vec4 gravityColor{ 0.20f, 0.90f, 0.35f, 1.0f };    // zielony
    glm::vec4 planeColor{ 0.24f, 0.28f, 0.35f, 0.60f };     // półprzezroczysta siatka podłogi
    glm::vec4 pivotColor{ 0.95f, 0.20f, 0.20f, 1.0f };     // czerwony punkt podparcia
    glm::vec4 tipColor{ 1.00f, 0.85f, 0.10f, 1.0f };       // złoty znacznik czubka

    glm::vec3 lightPos{ 5.0f, 10.0f, 7.0f };
    float diagonalRadius = 0.022f;
    float markerRadius = 0.055f;
    float gravityArrowLength = 1.8f;
};

class CubeSimUI : public UI {
public:
    CubePhysics& physics;
    CubeVisualSettings visual;
    Camera& camera;

    int activePresetIdx = 0;

public:
    CubeSimUI(int width, CubePhysics& phys, Camera& cam);
    ~CubeSimUI() override = default;

    void renderUI(Window& window) override;

private:
    void renderSimulationControls();
    void renderVisualizationTab();
    void renderPhysicsParametersTab();
};
