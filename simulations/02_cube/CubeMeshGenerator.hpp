#pragma once
#include <memory>
#include <vector>
#include <glm/glm.hpp>

class Mesh;

class CubeMeshGenerator {
public:
    // Pełny sześcian z narożnikiem w (0, 0, 0) i główną przekątną wzdłuż osi +Y (0, sqrt(3), 0), z normalnymi ścian
    static std::shared_ptr<Mesh> GetCornerCubeMesh();

    // Siatka poziomego czworokąta (półprzezroczysta płaszczyzna prostopadła do pionu/grawitacji)
    static std::shared_ptr<Mesh> GetPlaneMesh(float size = 8.0f);

    // Siatka współrzędnych dla płaszczyzny podłoża
    static std::shared_ptr<Mesh> GetGridMesh(float size = 10.0f, float step = 0.5f);

    // Siatka stożka (podstawa w Y=0, wierzchołek w Y=h, promień r)
    static std::shared_ptr<Mesh> GetConeMesh(float r = 1.0f, float h = 1.0f, int div_circ = 24);

    // Prosta, dwupunktowa linia jednostkowa od (0,0,0) do (0,1,0)
    static std::shared_ptr<Mesh> GetUnitLineMesh();

    // Aktualizacja dynamicznej siatki trajektorii
    static std::shared_ptr<Mesh> CreateTrajectoryMesh();
    static void UpdateTrajectoryMesh(const std::shared_ptr<Mesh>& mesh, const std::vector<glm::vec3>& points);

    // Funkcja pomocnicza obliczająca macierz transformacji, która odwzorowuje jednostkowy walec (wyśrodkowany w Y=0, wysokość=1)
    // tak, aby łączył punkt A z punktem B przy zadanym promieniu
    static glm::mat4 ComputeCylinderTransform(const glm::vec3& pA, const glm::vec3& pB, float radius);

    // Funkcja pomocnicza obliczająca macierz transformacji, która umieszcza jednostkowy stożek/grot strzałki w punkcie tip, skierowany w zadanym kierunku
    static glm::mat4 ComputeConeTransform(const glm::vec3& tipPos, const glm::vec3& dir, float length, float radius);
};
