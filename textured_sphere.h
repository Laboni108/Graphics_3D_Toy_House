#pragma once
// textured_sphere.h
// ============================================================
// Sphere geometry with equirectangular (spherical) UV coords.
//
// Vertex layout  (8 floats per vertex):
//   location 0 : position   (3 floats)
//   location 1 : color      (3 floats)   -- tinted with texture
//   location 2 : texcoord   (2 floats)
//
// UV mapping  (equirectangular projection):
//   u = phi   / (2*PI)    -- 0..1 around the circumference
//   v = 1 - theta / PI    -- 1 at top pole, 0 at bottom pole
//
// Notes on curvature:
//   The sphere is parametric: each vertex is derived from two
//   angles theta (polar) and phi (azimuthal).  Because the
//   angles map linearly to u/v, the texture wraps smoothly
//   over every curved surface.
//
//   Polar pinching: at the two poles all vertices share the
//   same geometric point but have different u values; this
//   produces the classic "squish" at the apex.  For a cockpit
//   dome facing the player, only the equatorial band is
//   visible so the pinching is hidden at the very top of the
//   dome and has no practical impact on appearance.
//
//   To avoid a seam discontinuity each ring gets (segments+1)
//   vertices, with the last one being a duplicate of the first
//   but at u=1.  This lets the texture repeat seamlessly.
// ============================================================

#ifndef TEXTURED_SPHERE_H
#define TEXTURED_SPHERE_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

#include "sphere.h"    // re-use SphereConfig

// ============================================================
// TEXTURED SPHERE CLASS
// ============================================================
class TexturedSphere
{
public:
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    SphereConfig config;
    int indexCount = 0;

    TexturedSphere(SphereConfig cfg = SphereConfig())
        : config(cfg)
    {
        setup();
    }

    // ========================================================
    // BUILD VAO/VBO/EBO WITH UV COORDS
    // ========================================================
    void setup()
    {
        std::vector<float>        vertices;
        std::vector<unsigned int> indices;

        const float PI = 3.14159265359f;
        float     r = config.radius;
        int       segs = config.segments;   // columns (phi)
        int       rngs = config.rings;      // rows    (theta)
        glm::vec3 col = config.color;

        // Each ring has (segs+1) vertices so the u=0 and u=1
        // edges are separate --- no seam artefact.
        for (int ri = 0; ri <= rngs; ri++)
        {
            float theta = PI * ri / rngs;   // 0 (top) .. PI (bottom)
            float sinTheta = sinf(theta);
            float cosTheta = cosf(theta);
            // v=1 at top pole, v=0 at bottom pole
            float vCoord = 1.0f - (float)ri / (float)rngs;

            for (int si = 0; si <= segs; si++)
            {
                float phi = 2.0f * PI * si / segs;   // 0 .. 2*PI
                float uCoord = (float)si / (float)segs;  // 0..1

                float x = r * cosf(phi) * sinTheta;
                float y = r * cosTheta;
                float z = r * sinf(phi) * sinTheta;

                // position
                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(z);
                // color tint  (multiplied with texture in shader)
                vertices.push_back(col.r);
                vertices.push_back(col.g);
                vertices.push_back(col.b);
                // UV
                vertices.push_back(uCoord);
                vertices.push_back(vCoord);
            }
        }

        // ---- Index generation (quads → two triangles) ----
        int rowLen = segs + 1;
        for (int ri = 0; ri < rngs; ri++)
        {
            for (int si = 0; si < segs; si++)
            {
                unsigned int tl = ri * rowLen + si;
                unsigned int tr = ri * rowLen + si + 1;
                unsigned int bl = (ri + 1) * rowLen + si;
                unsigned int br = (ri + 1) * rowLen + si + 1;

                indices.push_back(tl); indices.push_back(bl); indices.push_back(tr);
                indices.push_back(tr); indices.push_back(bl); indices.push_back(br);
            }
        }

        indexCount = (int)indices.size();

        // ---- Upload ----
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER,
            vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        const int stride = 8 * sizeof(float);

        // location 0 : position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(0);

        // location 1 : color tint
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // location 2 : UV
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }

    void draw()
    {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    ~TexturedSphere()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
};

#endif // TEXTURED_SPHERE_H