#include "JellyMeshGenerator.hpp"
#include "core/MeshGenerator.hpp"

JellyMeshGenerator::MeshData JellyMeshGenerator::GetUnitCubeSurface(int div) {
    MeshData data;
    for (int ax = 0; ax < 3; ++ax) {
        for (int side = 0; side < 2; ++side) {
            // Osie styczne uporządkowane tak, aby cross(t1, t2) wskazywał na zewnątrz (kolejność cykliczna dla +, zamieniona dla -)
            int t1 = (ax + (side ? 1 : 2)) % 3;
            int t2 = (ax + (side ? 2 : 1)) % 3;
            glm::vec3 n(0.0f);
            n[ax] = side ? 1.0f : -1.0f;

            unsigned base = static_cast<unsigned>(data.vertices.size() / 6);
            for (int y = 0; y <= div; ++y) {
                for (int x = 0; x <= div; ++x) {
                    glm::vec3 q(0.0f);
                    q[ax] = static_cast<float>(side);
                    q[t1] = static_cast<float>(x) / div;
                    q[t2] = static_cast<float>(y) / div;
                    data.vertices.insert(data.vertices.end(), { q.x, q.y, q.z, n.x, n.y, n.z });
                }
            }
            for (int y = 0; y < div; ++y) {
                for (int x = 0; x < div; ++x) {
                    unsigned i0 = base + y * (div + 1) + x;
                    unsigned i1 = i0 + 1;
                    unsigned i2 = i0 + div + 2;
                    unsigned i3 = i0 + div + 1;
                    data.indices.insert(data.indices.end(), { i0, i1, i2, i0, i2, i3 });
                }
            }
        }
    }
    return data;
}

JellyMeshGenerator::MeshData JellyMeshGenerator::GetTorusInUnitCube(float r, float R, int div_r, int div_R) {
    auto [vertices, indices] = MeshGenerator::GetTorusVerticies(r, R, div_r, div_R);

    // przeskalowanie żeby torus mieścił się w kostce jednostkowej [0,1]^3 (z małym marginesem 0.05)
    float s = 0.45f / (R + r);
    for (size_t o = 0; o < vertices.size(); o += 6)
        for (int c = 0; c < 3; ++c)
            vertices[o + c] = 0.5f + s * vertices[o + c];

    return { vertices, indices };
}

std::vector<unsigned> JellyMeshGenerator::GetCubeEdgeIndices(unsigned offset) {
    std::vector<unsigned> indices;
    for (unsigned n = 0; n < 8; ++n)
        for (unsigned bit : { 1u, 2u, 4u })
            if (!(n & bit)) // krawędź do sąsiedniego narożnika różniącego się jedną współrzędną
                indices.insert(indices.end(), { offset + n, offset + (n | bit) });
    return indices;
}

std::vector<float> JellyMeshGenerator::Flatten(const glm::vec3* points, size_t count) {
    std::vector<float> out;
    out.reserve(count * 3);
    for (size_t i = 0; i < count; ++i)
        out.insert(out.end(), { points[i].x, points[i].y, points[i].z });
    return out;
}
