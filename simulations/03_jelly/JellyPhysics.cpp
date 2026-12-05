#include "JellyPhysics.hpp"
#include <glm/gtc/random.hpp>
#include <cmath>

JellyPhysics::JellyPhysics()
{
    buildSprings();
    reset();
}

glm::vec3 JellyPhysics::restPoint(int i, int j, int k) const
{
    // P_ijk = a * (i/3, j/3, k/3), shifted so the cube is centered in the frame
    glm::vec3 local = a * (glm::vec3(i, j, k) / float(N - 1) - 0.5f);
    return framePos + frameRot * local;
}

int JellyPhysics::idx(int i, int j, int k)
{
    return (i * N + j) * N + k;
}

glm::ivec3 JellyPhysics::cornerCoords(int n)
{
    return (N - 1) * glm::ivec3((n >> 2) & 1, (n >> 1) & 1, n & 1);
}

// Maps corner number n (0..7) to the flat index of the control point at that cube corner.
// Bits of n select the corner: bit 2 -> x (i), bit 1 -> y (j), bit 0 -> z (k);
// a set bit means the far side (N - 1), a cleared bit means 0.
// Example :
//   n = 5 = 0b101 -> (i, j, k) = (3, 0, 3) -> idx = (3 * 4 + 0) * 4 + 3 = 51
//   n = 0 -> (0, 0, 0) -> 0,   n = 7 -> (3, 3, 3) -> 63
int JellyPhysics::cornerIndex(int n)
{
    glm::ivec3 c = cornerCoords(n);
    return idx(c.x, c.y, c.z);
}

std::array<glm::vec3, 8> JellyPhysics::frameCorners() const
{
    std::array<glm::vec3, 8> c;
    for (int n = 0; n < 8; ++n)
    {
        glm::ivec3 g = cornerCoords(n);
        c[n] = restPoint(g.x, g.y, g.z);
    }
    return c;
}

void JellyPhysics::buildSprings()
{
    springs.clear();

    const float spacing = a / (N - 1);

    const float edgeL0 = spacing;
    const float diagL0 = spacing * std::sqrt(2.0f);

    std::vector<JellyPhysics::Spring> diagonals;

    for (int i = 0; i < N; ++i)
    {
        for (int j = 0; j < N; ++j)
        {
            for (int k = 0; k < N; ++k)
            {

                // Loop over all neighbour offsets
                for (int di = -1; di <= 1; ++di)
                {
                    for (int dj = -1; dj <= 1; ++dj)
                    {
                        for (int dk = -1; dk <= 1; ++dk)
                        {
                            int nonZero = (di != 0) + (dj != 0) + (dk != 0);

                            // skip self and longest diagonal
                            if (nonZero == 0 || nonZero == 3)
                            {
                                continue;
                            }

                            // Take each pair once
                            if (di < 0 || (di == 0 && (dj < 0 || (dj == 0 && dk < 0))))
                                continue;

                            // Neighbour coordinates
                            const int ni = i + di;
                            const int nj = j + dj;
                            const int nk = k + dk;

                            // Skip neighbours outside the grid (ni >= 0 is guaranteed since di >= 0)
                            if (ni >= N || nj < 0 || nj >= N || nk < 0 || nk >= N)
                                continue;

                            // Create the spring in the matching list
                            const int p1 = idx(i, j, k);
                            const int p2 = idx(ni, nj, nk);
                            if (nonZero == 1)
                            {
                                springs.push_back({p1, p2, edgeL0});
                            }
                            else
                            {
                                diagonals.push_back({p1, p2, diagL0});
                            }
                        }
                    }
                }
            }
        }
    }

    edgeSpringCount = static_cast<int>(springs.size());
    springs.insert(springs.end(), diagonals.begin(), diagonals.end());
}

void JellyPhysics::reset()
{
    t = 0.0f;
    timeAccumulator = 0.0f;
    framePos = glm::vec3(0.0f);
    frameRot = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            for (int k = 0; k < N; ++k)
            {
                p[idx(i, j, k)] = restPoint(i, j, k);
                v[idx(i, j, k)] = glm::vec3(0.0f);
            }
}

void JellyPhysics::disturb()
{
    for (auto &vel : v)
        vel += glm::ballRand(disturbance);
}

void JellyPhysics::step()
{
    // Force accumulator, one entry per mass point
    std::array<glm::vec3, COUNT> f;
    f.fill(glm::vec3(0.0f)); // start each step with zero force

    // Mass-mass springs: f = -k * l' - c1 * l, acting along the spring (l = |P1 - P2| - l0)
    for (const auto &s : springs)
    {
        glm::vec3 d = p[s.i] - p[s.j]; // vector from j to i
        float len = glm::length(d);    // current spring length
        if (len < 1e-6f)
            continue; // direction undefined, skip
        glm::vec3 dir = d / len;       // unit spring axis
        float l = len - s.l0;          // elongation (+ stretched, - compressed)
        float ldot = glm::dot(v[s.i] - v[s.j], dir); // rate of elongation
        glm::vec3 F = (-k * ldot - c1 * l) * dir;
        f[s.i] += F;
        f[s.j] -= F;
    }

    // Corner-frame springs: rest length 0, stiffness c2
    auto corners = frameCorners(); // world-space frame corner targets
    for (int n = 0; n < 8; ++n)
    {
        int i = cornerIndex(n);           // jelly corner point
        glm::vec3 d = p[i] - corners[n];  // offset from frame corner
        float len = glm::length(d);       // = elongation (l0 = 0)
        if (len < 1e-6f)
            continue; // already at target
        glm::vec3 dir = d / len;          // unit axis toward point
        // Damp velocity along axis, pull back toward the frame
        f[i] += (-k * glm::dot(v[i], dir) - c2 * len) * dir;
    }

    // Semi-implicit Euler, then resolve collisions with the bounding box
    for (int i = 0; i < COUNT; ++i)
    {
        v[i] += (f[i] / m) * delta; // velocity first (a = F / m)
        p[i] += v[i] * delta;       // then position with new velocity
        collide(p[i], v[i]);        // keep point inside the box
    }

    t += delta; // advance simulation time
}

void JellyPhysics::collide(glm::vec3 &pos, glm::vec3 &vel) const
{
    // Chosen model: v_after = (-mu * vx, vy, vz) - only the normal component is damped (mu = 0 sticks to the wall).
    for (int ax = 0; ax < 3; ++ax) // x, y, z
    {
        // Repeat while outside the box on this axis (capped at 16)
        for (int it = 0; it < 16 && std::abs(pos[ax]) > boxHalf[ax]; ++it)
        {
            // Pick the wall that was crossed, mirror the overshoot and reverse velocity
            float wall = pos[ax] > 0.0f ? boxHalf[ax] : -boxHalf[ax];
            pos[ax] = wall - mu * (pos[ax] - wall);
            vel[ax] = -mu * vel[ax]; 
        }
        pos[ax] = glm::clamp(pos[ax], -boxHalf[ax], boxHalf[ax]); 
    }
}

void JellyPhysics::update(float realDt)
{
    if (!isRunning)
        return;

    float effectiveDt = realDt * simTimeSpeed;
    if (effectiveDt <= 0.0f)
        return;

    timeAccumulator += effectiveDt;

    int stepsTaken = 0;
    while (timeAccumulator >= delta && stepsTaken < maxSubStepsPerFrame)
    {
        step();
        timeAccumulator -= delta;
        stepsTaken++;
    }
}
