#version 430 core

// Wierzchołki spoczynkowe z C = [0,1]^3 odwzorowywane przez bryłę Béziera F(u,v,w) = sum P_ijk B_i(u) B_j(v) B_k(w)
layout(location = 0) in vec3 aPos;    // (u, v, w) w kostce jednostkowej
layout(location = 1) in vec3 aNormal; // normalna spoczynkowa

out vec3 FragPos;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// Punkty kontrolne siatki 4x4x4, indeks (i * 4 + j) * 4 + k (jak JellyPhysics::idx)
uniform vec3 controlPoints[64];

// Wielomiany Bernsteina stopnia 3 i ich pochodne
void bernstein(float t, out vec4 B, out vec4 dB)
{
    float s = 1.0 - t;
    B  = vec4(s * s * s, 3.0 * t * s * s, 3.0 * t * t * s, t * t * t);
    dB = vec4(-3.0 * s * s, 3.0 * s * s - 6.0 * t * s, 6.0 * t * s - 3.0 * t * t, 3.0 * t * t);
}

void main()
{
    vec4 Bu, Bv, Bw, dBu, dBv, dBw;
    bernstein(aPos.x, Bu, dBu);
    bernstein(aPos.y, Bv, dBv);
    bernstein(aPos.z, Bw, dBw);

    // Wartość i pochodne cząstkowe do obliczenia normalnej
    vec3 F = vec3(0.0), Fu = vec3(0.0), Fv = vec3(0.0), Fw = vec3(0.0);
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            // Krzywa wzdłuż w dla ustalonych (i, j) i jej pochodna
            vec3 G = vec3(0.0), Gw = vec3(0.0);
            for (int k = 0; k < 4; ++k) {
                vec3 p = controlPoints[(i * 4 + j) * 4 + k];
                G  += p * Bw[k];
        //        Gw += p * dBw[k];
            }
            F  += G  * (Bu[i]  * Bv[j]);
        //    Fu += G  * (dBu[i] * Bv[j]);
        //    Fv += G  * (Bu[i]  * dBv[j]);
        //    Fw += Gw * (Bu[i]  * Bv[j]);
        }

    // normalna = macierz dopełnień jakobianu razy normalna spoczynkowa:
    // (Fv x Fw) * n.x + (Fw x Fu) * n.y + (Fu x Fv) * n.z

    // wyobrazajac sobie nieskonczenie mala kostke wycieta z modelu przed deformacją,
    // rozpieta na punktach (u,v,w), (u+du,v,w)...
    // krawedzie tej kostki pokrywaja sie z osiami XYZ
    
    // po deformacji bedzie rozpieta na punktach F(u,v,w), F(u+du,v,w)...
    // krawedzie tej kostki beda pokrywaly sie z Fu, Fv, Fw
    // czyli Fu, Fv, Fw buduja macierz przekształcenia F

    // dla wektora t i normalnej n chcemy zachowac ortogonalnosc po przeksztalceniu liniowym
    // wiec szukamy macierzy G takiej, że (Gn)^T * Mt = 0
    // z tego wynika, że G = (M^-1)^T

    FragPos = vec3(model * vec4(F, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
