#pragma once
#include "JellyPhysics.hpp"
#include <glm/glm.hpp>
#include <array>
#include <vector>

class JellyMeshGenerator {
public:
    // Przeplatane dane wierzchołków: pozycja (3) + normalna (3)
    struct MeshData {
        std::vector<float> vertices;
        std::vector<unsigned> indices;
    };

    // Brzeg kostki jednostkowej C = [0,1]^3 jako 6 siatek (div x div), normalne skierowane na zewnątrz, kolejność CCW
    static MeshData GetUnitCubeSurface(int div);

    // Torus (złożona siatka trójkątów) wpisany w C = [0,1]^3
    static MeshData GetTorusInUnitCube(float r, float R, int div_r, int div_R);

    // Odwzorowuje wierzchołki spoczynkowe z C przez bryłę Béziera F(u,v,w) = sum P_ijk B_i(u) B_j(v) B_k(w)
    static std::vector<float> Deform(const std::array<glm::vec3, JellyPhysics::COUNT>& P, const std::vector<float>& rest);

    // Indeksy linii 12 krawędzi sześcianu, którego narożniki n = 0..7 są zapisane pod offset + n (bity = x, y, z)
    static std::vector<unsigned> GetCubeEdgeIndices(unsigned offset = 0);

    // Pozycje -> płaska tablica float (dla siatek linii)
    static std::vector<float> Flatten(const glm::vec3* points, size_t count);
};
