#pragma once
#include "core/UI.hpp"
#include "JellyPhysics.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct JellyVisualSettings {
    bool showPoints = true;
    bool showShortSprings = true;
    bool showLongSprings = false;
    bool showFrame = true;
    bool showBox = true;
    bool showJelly = true;
    bool showObject = true;

    glm::vec4 pointColor{ 0.95f, 0.25f, 0.25f, 1.0f };       // czerwone masy
    glm::vec4 shortSpringColor{ 0.25f, 0.25f, 0.30f, 1.0f }; // ciemny łupkowy (kontrast na kremowym tle)
    glm::vec4 longSpringColor{ 0.50f, 0.50f, 0.58f, 1.0f };  // średnioszary
    glm::vec4 frameColor{ 0.00f, 0.55f, 0.75f, 1.0f };       // morski
    glm::vec4 boxColor{ 0.55f, 0.50f, 0.42f, 1.0f };         // ciepłoszara siatka krawędzi
    glm::vec4 boxWallColor{ 1.00f, 0.96f, 0.86f, 0.35f };    // przezroczyste kremowe ściany
    glm::vec4 jellyColor{ 0.35f, 0.85f, 0.35f, 0.55f };      // półprzezroczysty zielony
    glm::vec4 objectColor{ 0.95f, 0.55f, 0.15f, 1.0f };      // ciepły bursztynowy

    glm::vec3 lightPos{ 5.0f, 10.0f, 7.0f };
    float pointRadius = 0.03f;
};

class JellySimUI : public UI {
public:
    JellyPhysics& physics;
    JellyVisualSettings visual;

public:
    JellySimUI(int width, JellyPhysics& phys);
    ~JellySimUI() override = default;

    void renderUI(Window& window) override;

private:
    void renderSimulationControls();
    void renderVisualizationTab();
    void renderPhysicsParametersTab();

    glm::vec3 frameEulerDeg{ 0.0f };                    // katy ramki pokazywane w UI
    glm::quat frameRotSynced{ 1.0f, 0.0f, 0.0f, 0.0f }; // frameRot z ostatniej klatki UI
};
