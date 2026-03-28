#pragma once
// textured_capsule.h
// ============================================================
// Capsule geometry with cylindrical UV coordinates.
//
// Vertex layout  (8 floats per vertex):
//   location 0 : position   (3 floats)
//   location 1 : color      (3 floats)   -- tinted with texture
//   location 2 : texcoord   (2 floats)   -- u=around, v=length
//
// UV mapping:
//   u : phi / 2PI  (0→1 around the circumference)
//   v : row / totalRows  (0 = top cap, 1 = bottom cap)
//
// The shader must read layout(location=2) in vec2 aTexCoord,
// and use the uniform bool useTexture / sampler2D bodyTexture.
// ============================================================

#ifndef TEXTURED_CAPSULE_H
#define TEXTURED_CAPSULE_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

// Reuse CapsuleConfig from capsule.h (already included elsewhere;
// guard against double-include by re-using the same struct)
#include "capsule.h"

// ============================================================
// TEXTURED CAPSULE CLASS
// ============================================================
class TexturedCapsule
{
public:
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    CapsuleConfig config;
    int indexCount = 0;

    TexturedCapsule(CapsuleConfig cfg = CapsuleConfig())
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
        float radius = config.radius;
        float height = config.height;
        int   segments = config.segments;
        int   rings = config.rings;
        glm::vec3 c = config.color;

        float cylinderHeight = height - 2.0f * radius;
        if (cylinderHeight < 0.0f) cylinderHeight = 0.0f;
        float halfCyl = cylinderHeight / 2.0f;

        // --- Total row count for v-coord normalization ---
        // rings/2 top-cap rows + cylinder bands + rings/2 bottom-cap rows
        int topRows = rings / 2 + 1;
        int cylRows = 2;          // top and bottom of the cylinder
        int botRows = rings / 2 + 1;
        int totalRows = topRows + cylRows + botRows - 2; // shared seams

        // We compute per-row v as each row index / (totalRows-1).
        // Track current row index as we generate sections.

        // Helper lambda: push one vertex
        auto push = [&](float x, float y, float z, float u, float v_coord)
            {
                vertices.push_back(x);  vertices.push_back(y);  vertices.push_back(z);
                vertices.push_back(c.r); vertices.push_back(c.g); vertices.push_back(c.b);
                vertices.push_back(u);  vertices.push_back(v_coord);
            };

        // rowOffsets[section] records the first vertex row of that section
        // so we can stitch indices across sections.

        // ---- TOP HEMISPHERE  (rings/2 + 1 rows) ----
        int vRow = 0;
        for (int ring = 0; ring <= rings / 2; ring++, vRow++)
        {
            float theta = PI * ring / rings;
            float sinTheta = sinf(theta);
            float cosTheta = cosf(theta);
            float vCoord = (float)vRow / (float)(totalRows - 1);

            for (int seg = 0; seg <= segments; seg++)
            {
                float phi = 2.0f * PI * seg / segments;
                float u = (float)seg / (float)segments;
                float x = radius * cosf(phi) * sinTheta;
                float y = radius * cosTheta + halfCyl;
                float z = radius * sinf(phi) * sinTheta;
                push(x, y, z, u, vCoord);
            }
        }

        // ---- CYLINDER SIDE  (2 extra rows: top-edge and bottom-edge) ----
        // The hemisphere ends at the equator (already one row).
        // We add one more at y = -halfCyl to close the cylinder.
        {
            float vTop = (float)vRow / (float)(totalRows - 1);
            float vBot = (float)(vRow + 1) / (float)(totalRows - 1);
            // top ring row is already the last row of hemisphere
            // add the bottom cylinder ring
            vRow++;
            for (int seg = 0; seg <= segments; seg++)
            {
                float phi = 2.0f * PI * seg / segments;
                float u = (float)seg / (float)segments;
                float x = radius * cosf(phi);
                float y = -halfCyl;
                float z = radius * sinf(phi);
                push(x, y, z, u, vBot);
            }
        }

        // ---- BOTTOM HEMISPHERE  (rings/2 + 1 rows) ----
        for (int ring = rings / 2; ring <= rings; ring++, vRow++)
        {
            float theta = PI * ring / rings;
            float sinTheta = sinf(theta);
            float cosTheta = cosf(theta);
            float vCoord = (float)vRow / (float)(totalRows - 1);

            for (int seg = 0; seg <= segments; seg++)
            {
                float phi = 2.0f * PI * seg / segments;
                float u = (float)seg / (float)segments;
                float x = radius * cosf(phi) * sinTheta;
                float y = radius * cosTheta - halfCyl;
                float z = radius * sinf(phi) * sinTheta;
                push(x, y, z, u, vCoord);
            }
        }

        // ---- INDEX GENERATION ----
        // Every pair of consecutive rows (each with segments+1 vertices)
        // forms a quad strip.
        int rowLen = segments + 1;
        int numRows = (int)(vertices.size() / 8) / rowLen;

        for (int r = 0; r < numRows - 1; r++)
        {
            for (int s = 0; s < segments; s++)
            {
                unsigned int tl = r * rowLen + s;
                unsigned int tr = r * rowLen + s + 1;
                unsigned int bl = (r + 1) * rowLen + s;
                unsigned int br = (r + 1) * rowLen + s + 1;
                indices.push_back(tl); indices.push_back(bl); indices.push_back(tr);
                indices.push_back(tr); indices.push_back(bl); indices.push_back(br);
            }
        }

        indexCount = (int)indices.size();

        // ---- UPLOAD ----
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

        // location 1 : color
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // location 2 : texture coordinate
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

    ~TexturedCapsule()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
};

#endif // TEXTURED_CAPSULE_H