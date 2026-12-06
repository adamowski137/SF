#include "CubeSimApp.hpp"
#include "CubeMeshGenerator.hpp"
#include "core/MeshGenerator.hpp"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

CubeSimApp::CubeSimApp(int width, int height, int ui_width)
    : App(width, height, ui_width, "SF - 02 Spinning Cube (Baczek) Simulation")
{
    // Ustawienie pozycji i orientacji kamery dla dobrej początkowej perspektywy 3D
    camera.reset(-3.14159f / 4.0f, -3.14159f / 6.0f, 4.5f, glm::vec3(0.0f, 0.5f, 0.0f));

    // Inicjalizacja UI
    auto customUI = std::make_unique<CubeSimUI>(ui_width, physics, camera);
    cubeUI = customUI.get();
    ui = std::move(customUI);
    ui->initImGui(window.getNativeWindow());
}

void CubeSimApp::init() {
    cornerCubeMesh = CubeMeshGenerator::GetCornerCubeMesh();
    gridMesh = CubeMeshGenerator::GetGridMesh(12.0f, 0.5f);
    cylinderMesh = MeshGenerator::GetCylinderMesh(1.0f, 1.0f, 24, 2);
    coneMesh = CubeMeshGenerator::GetConeMesh(1.0f, 1.0f, 24);
    sphereMesh = MeshGenerator::GetSphereMesh();
    trajectoryMesh = CubeMeshGenerator::CreateTrajectoryMesh();

    lastFrameTime = glfwGetTime();
}

void CubeSimApp::update(float dt) {
    (void)dt;
    double curTime = glfwGetTime();
    float realDt = static_cast<float>(curTime - lastFrameTime);
    lastFrameTime = curTime;

    if (realDt < 0.0f) realDt = 0.0f;
    if (realDt > 0.1f) realDt = 0.1f;

    physics.update(realDt);

    // Aktualizacja dynamicznej siatki linii trajektorii w OpenGL
    if (physics.trajectory.size() >= 2) {
        CubeMeshGenerator::UpdateTrajectoryMesh(trajectoryMesh, physics.trajectory);
    }
}

void CubeSimApp::processInput() {
    App::processInput();

    // Przełączanie Play / Pause spacją
    if (inputHandler.isPressed(ImGuiKey_Space, false)) {
        physics.isRunning = !physics.isRunning;
    }
}

void CubeSimApp::renderScene() {
    if (!renderer || !cubeUI) return;

    renderer->setLighting(cubeUI->visual.lightPos, camera.getPosition());

    // 1. Siatka odniesienia (półprzezroczysta płaszczyzna prostopadła do wektora grawitacji) (Krok 1.1)
    if (cubeUI->visual.showPerpendicularPlane && gridMesh) {
        renderer->drawLines(gridMesh, glm::mat4(1.0f), cubeUI->visual.planeColor, 1.0f);
    }

    // 3. Wektor kierunku grawitacji (strzałka)
    if (cubeUI->visual.showGravityVector && cylinderMesh && coneMesh) {
        glm::vec3 gDirNorm = glm::normalize(physics.gravityDir);
        float arrowLen = cubeUI->visual.gravityArrowLength;
        glm::vec3 startPos(0.0f, 0.0f, 0.0f);
        glm::vec3 endPos = startPos + gDirNorm * arrowLen;
        float shaftRadius = 0.015f;
        float headLen = std::min(0.25f, arrowLen * 0.4f);
        float headRadius = 0.05f;

        // Trzon
        glm::vec3 shaftEnd = endPos - gDirNorm * headLen;
        glm::mat4 modelShaft = CubeMeshGenerator::ComputeCylinderTransform(startPos, shaftEnd, shaftRadius);
        renderer->drawMeshPhong(cylinderMesh, modelShaft, cubeUI->visual.gravityColor);

        // Grot strzałki (stożek)
        glm::mat4 modelCone = CubeMeshGenerator::ComputeConeTransform(endPos, gDirNorm, headLen, headRadius);
        renderer->drawMeshPhong(coneMesh, modelCone, cubeUI->visual.gravityColor);
    }

    // 4. Macierz modelu sześcianu: zaczepiona w nieruchomym wierzchołku (0, 0, 0)
    glm::mat4 modelCube = glm::mat4_cast(physics.Q) *
                          glm::scale(glm::mat4(1.0f), glm::vec3(physics.a));

    // Pełny sześcian
    if (cubeUI->visual.showCube && cornerCubeMesh) {
        renderer->drawMeshPhong(cornerCubeMesh, modelCube, cubeUI->visual.cubeColor);
    }

    // 5. Przekątna sześcianu od nieruchomego narożnika do wolnego czubka (Krok 1.1)
    glm::vec3 tipPos = physics.getTipWorldPosition();
    if (cubeUI->visual.showDiagonal && cylinderMesh) {
        glm::mat4 modelDiag = CubeMeshGenerator::ComputeCylinderTransform(glm::vec3(0.0f), tipPos, cubeUI->visual.diagonalRadius);
        renderer->drawMeshPhong(cylinderMesh, modelDiag, cubeUI->visual.diagonalColor);
    }

    // 6. Punkty charakterystyczne (nieruchomy punkt podparcia i wolny czubek przekątnej)
    if (cubeUI->visual.showMarkers && sphereMesh) {
        // Punkt podparcia w początku układu (0, 0, 0)
        glm::mat4 modelPivot = glm::scale(glm::mat4(1.0f), glm::vec3(cubeUI->visual.markerRadius));
        renderer->drawMeshPhong(sphereMesh, modelPivot, cubeUI->visual.pivotColor);

        // Wolny czubek
        glm::mat4 modelTip = glm::translate(glm::mat4(1.0f), tipPos) *
                             glm::scale(glm::mat4(1.0f), glm::vec3(cubeUI->visual.markerRadius));
        renderer->drawMeshPhong(sphereMesh, modelTip, cubeUI->visual.tipColor);
    }

    // 7. Trajektoria wolnego końca przekątnej (Krok 1.1 i 1.3)
    if (cubeUI->visual.showTrajectory && trajectoryMesh && physics.trajectory.size() >= 2) {
        renderer->drawLines(trajectoryMesh, glm::mat4(1.0f), cubeUI->visual.trajectoryColor, 2.5f);
    }
}
