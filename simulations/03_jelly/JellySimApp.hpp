#pragma once

#include "core/App.hpp"
#include "core/Mesh.hpp"
#include "JellyPhysics.hpp"
#include "JellyMeshGenerator.hpp"
#include "JellySimUI.hpp"
#include <memory>
#include <vector>

class JellySimApp : public App {
private:
    JellyPhysics physics;
    JellySimUI* jellyUI = nullptr; // nieposiadający wskaźnik na App::ui

    // Geometria spoczynkowa w C = [0,1]^3 (statyczna), deformowana w vertex shaderze Béziera
    static constexpr const char* BEZIER_SHADER = "bezier";

    // Siatki
    std::shared_ptr<Mesh> jellyMesh, objectMesh, sphereMesh;
    std::shared_ptr<Mesh> boxMesh, boxWallsMesh, frameMesh, edgeSpringMesh, diagSpringMesh;
    std::vector<unsigned> frameIdx, edgeSpringIdx, diagSpringIdx;

    double lastFrameTime = 0.0;
    const float frameMoveSpeed = 0.0013f; // jednostki świata na piksel (skalowane odległością kamery)
    const float frameRotSpeed = 0.01f;    // radiany na piksel

public:
    JellySimApp(int width, int height, int ui_width = 580);
    ~JellySimApp() override = default;

protected:
    void init() override;
    void update(float dt) override;
    void renderScene() override;
    void processInput() override;

private:
    void updateMeshes();
};
