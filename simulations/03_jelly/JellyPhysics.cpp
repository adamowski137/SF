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
    // P_ijk = a * (i/3, j/3, k/3), przesunięte tak, aby sześcian był wyśrodkowany w ramce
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

// Odwzorowuje numer narożnika n (0..7) na indeks punktu kontrolnego w tym narożniku sześcianu.
// Bity n wybierają narożnik: bit 2 -> x (i), bit 1 -> y (j), bit 0 -> z (k);
// ustawiony bit oznacza dalszą stronę (N - 1), wyzerowany bit oznacza 0.
// Przykład:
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

    // dla każdego punktu
    for (int i = 0; i < N; ++i)
    {
        for (int j = 0; j < N; ++j)
        {
            for (int k = 0; k < N; ++k)
            {
                // Pętla po wszystkich przesunięciach sąsiadów
                for (int di = -1; di <= 1; ++di)
                {
                    for (int dj = -1; dj <= 1; ++dj)
                    {
                        for (int dk = -1; dk <= 1; ++dk)
                        {
                            int nonZero = (di != 0) + (dj != 0) + (dk != 0);

                            // pomiń samego siebie i najdłuższą przekątną
                            if (nonZero == 0 || nonZero == 3)
                            {
                                continue;
                            }

                            // Każdą parę bierzemy tylko raz
                            if (di < 0 || (di == 0 && (dj < 0 || (dj == 0 && dk < 0))))
                                continue;

                            // Współrzędne sąsiada
                            const int ni = i + di;
                            const int nj = j + dj;
                            const int nk = k + dk;

                            // Pomiń sąsiadów spoza siatki (ni >= 0 jest zagwarantowane, bo di >= 0)
                            if (ni >= N || nj < 0 || nj >= N || nk < 0 || nk >= N)
                                continue;

                            // Utwórz sprężynę w odpowiedniej liście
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
    std::array<glm::vec3, COUNT> f;
    f.fill(glm::vec3(0.0f));

    // Sprężyny masa-masa: f = -k * l' - c1 * l, działająca wzdłuż sprężyny (l = |P1 - P2| - l0)
    for (const auto &s : springs)
    {
        glm::vec3 d = p[s.i] - p[s.j]; // wektor od j do i
        float len = glm::length(d);    // aktualna długość sprężyny
        if (len < 1e-6f)
            continue; // kierunek nieokreślony, pomiń
        glm::vec3 dir = d / len;       // jednostkowa oś sprężyny
        float l = len - s.l0;          // wydłużenie (+ rozciągnięta, - ściśnięta)
        float ldot = glm::dot(v[s.i] - v[s.j], dir); // szybkość wydłużania
        glm::vec3 F = (-k * ldot - c1 * l) * dir;
        f[s.i] += F;
        f[s.j] -= F;
    }

    // Sprężyny narożnik-ramka: długość spoczynkowa 0, sztywność c2
    auto corners = frameCorners(); // docelowe narożniki ramki w przestrzeni świata
    for (int n = 0; n < 8; ++n)
    {
        int i = cornerIndex(n);           // narożny punkt galaretki
        glm::vec3 d = p[i] - corners[n];  // przesunięcie względem narożnika ramki
        float len = glm::length(d);       // = wydłużenie (l0 = 0)
        if (len < 1e-6f)
            continue; // już w punkcie docelowym
        glm::vec3 dir = d / len;          // jednostkowa oś w stronę punktu
        // Tłum prędkość wzdłuż osi, przyciągaj z powrotem do ramki
        f[i] += (-k * glm::dot(v[i], dir) - c2 * len) * dir;
    }

    for (int i = 0; i < COUNT; ++i)
    {
        v[i] += (f[i] / m) * delta;
        p[i] += v[i] * delta;
        collide(p[i], v[i]);        // utrzymaj punkt wewnątrz pudełka
    }

    t += delta;
}

void JellyPhysics::collide(glm::vec3 &pos, glm::vec3 &vel) const
{
    // Wybrany model: v_after = (-mu * vx, vy, vz) - tłumiona jest tylko składowa normalna (mu = 0 przykleja do ściany).
    for (int ax = 0; ax < 3; ++ax) // x, y, z
    {
        // Powtarzaj, dopóki punkt jest poza pudełkiem na tej osi (maksymalnie 16 razy)
        for (int it = 0; it < 16 && std::abs(pos[ax]) > boxHalf[ax]; ++it)
        {
            // Wybierz przekroczoną ścianę, odbij nadmiar przesunięcia i odwróć prędkość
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
