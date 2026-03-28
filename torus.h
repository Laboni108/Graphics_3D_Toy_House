#pragma once
// torus.h
#ifndef TORUS_H
#define TORUS_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <iostream>
#include <cmath>

// ==========================================
// TORUS CONFIGURATION
// ==========================================
struct TorusConfig {
    glm::vec3 position;
    glm::vec3 rotation;
    float majorRadius;  // Distance from center to tube center
    float minorRadius;  // Radius of the tube itself
    glm::vec3 color;
    int majorSegments;  // Segments around the major ring (donut circle)
    int minorSegments;  // Segments around the minor ring (tube cross-section)

    TorusConfig()
        : position(0.0f, 0.0f, 0.0f)
        , rotation(0.0f, 0.0f, 0.0f)
        , majorRadius(1.0f)
        , minorRadius(0.3f)
        , color(1.0f, 1.0f, 1.0f)
        , majorSegments(32)  // Default 32 segments for smooth donut
        , minorSegments(16)  // Default 16 segments for smooth tube
    {
    }
};

// ==========================================
// TORUS CLASS
// ==========================================
class Torus
{
public:
    unsigned int VAO, VBO, EBO;
    TorusConfig config;
    int indexCount;
    bool isSelected;

    Torus(TorusConfig cfg = TorusConfig())
        : config(cfg)
        , isSelected(false)
    {
        setup();
    }

    // ==========================================
    // SETUP VAO, VBO, EBO
    // ==========================================
    void setup()
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        float majorR = config.majorRadius;
        float minorR = config.minorRadius;
        int majorSeg = config.majorSegments;
        int minorSeg = config.minorSegments;
        glm::vec3 c = config.color;

        // ==========================================
        // GENERATE VERTICES USING TOROIDAL COORDINATES
        // ==========================================

        for (int i = 0; i <= majorSeg; i++)
        {
            float theta = 2.0f * 3.14159265359f * i / majorSeg;  // 0 to 2*PI (around donut)
            float cosTheta = cos(theta);
            float sinTheta = sin(theta);

            for (int j = 0; j <= minorSeg; j++)
            {
                float phi = 2.0f * 3.14159265359f * j / minorSeg;  // 0 to 2*PI (around tube)
                float cosPhi = cos(phi);
                float sinPhi = sin(phi);

                // Toroidal to Cartesian conversion
                float x = (majorR + minorR * cosPhi) * cosTheta;
                float y = minorR * sinPhi;
                float z = (majorR + minorR * cosPhi) * sinTheta;

                // Position
                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(z);

                // Color
                vertices.push_back(c.x);
                vertices.push_back(c.y);
                vertices.push_back(c.z);
            }
        }

        // ==========================================
        // GENERATE INDICES
        // ==========================================

        for (int i = 0; i < majorSeg; i++)
        {
            for (int j = 0; j < minorSeg; j++)
            {
                int current = i * (minorSeg + 1) + j;
                int next = current + minorSeg + 1;

                // First triangle
                indices.push_back(current);
                indices.push_back(next);
                indices.push_back(current + 1);

                // Second triangle
                indices.push_back(next);
                indices.push_back(next + 1);
                indices.push_back(current + 1);
            }
        }

        indexCount = static_cast<int>(indices.size());

        // ==========================================
        // CREATE BUFFERS
        // ==========================================
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // Color attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }

    // ==========================================
    // TRANSFORMATION METHODS
    // ==========================================

    // Translate (Move) the torus
    void Translate(float deltaTime, char axis, bool positive)
    {
        float moveSpeed = 2.0f * deltaTime;
        if (!positive)
            moveSpeed = -moveSpeed;

        if (axis == 'X')
            config.position.x += moveSpeed;
        else if (axis == 'Y')
            config.position.y += moveSpeed;
        else if (axis == 'Z')
            config.position.z += moveSpeed;
    }

    // Rotate the torus
    void Rotate(float deltaTime, char axis, bool positive)
    {
        float rotationSpeed = 45.0f * deltaTime;
        if (!positive)
            rotationSpeed = -rotationSpeed;

        if (axis == 'X')
            config.rotation.x -= rotationSpeed;
        else if (axis == 'Y')
            config.rotation.y -= rotationSpeed;
        else if (axis == 'Z')
            config.rotation.z -= rotationSpeed;

        // Keep angles in 0-360 range
        if (config.rotation.x >= 360.0f) config.rotation.x -= 360.0f;
        if (config.rotation.x < 0.0f) config.rotation.x += 360.0f;
        if (config.rotation.y >= 360.0f) config.rotation.y -= 360.0f;
        if (config.rotation.y < 0.0f) config.rotation.y += 360.0f;
        if (config.rotation.z >= 360.0f) config.rotation.z -= 360.0f;
        if (config.rotation.z < 0.0f) config.rotation.z += 360.0f;
    }

    // Scale the torus
    void Scale(float deltaTime, bool increase)
    {
        float scaleSpeed = 1.0f * deltaTime;
        if (!increase)
            scaleSpeed = -scaleSpeed;

        config.majorRadius += scaleSpeed;
        config.minorRadius += scaleSpeed;

        // Keep minimum scale
        if (config.majorRadius < 0.2f) config.majorRadius = 0.2f;
        if (config.minorRadius < 0.05f) config.minorRadius = 0.05f;

        // Keep maximum scale reasonable
        if (config.majorRadius > 10.0f) config.majorRadius = 10.0f;
        if (config.minorRadius > 5.0f) config.minorRadius = 5.0f;
    }

    // ==========================================
    // GET MODEL MATRIX
    // ==========================================
    glm::mat4 GetModelMatrix() const
    {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, config.position);
        model = glm::rotate(model, glm::radians(config.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(config.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(config.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        return model;
    }

    // ==========================================
    // SETTER METHODS
    // ==========================================
    void SetPosition(glm::vec3 pos) { config.position = pos; }
    void SetRotation(glm::vec3 rot) { config.rotation = rot; }
    void SetMajorRadius(float r) { config.majorRadius = r; }
    void SetMinorRadius(float r) { config.minorRadius = r; }
    void SetColor(glm::vec3 col) { config.color = col; }
    void SetMajorSegments(int seg) { config.majorSegments = seg; }
    void SetMinorSegments(int seg) { config.minorSegments = seg; }
    void Select() { isSelected = true; }
    void Deselect() { isSelected = false; }

    // ==========================================
    // DRAW TORUS
    // ==========================================
    void draw()
    {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    // ==========================================
    // PRINT INFO
    // ==========================================
    void PrintInfo(int id) const
    {
        std::cout << "Torus " << id << ": Pos(" << config.position.x << ", "
            << config.position.y << ", " << config.position.z << ") "
            << "MajorR: " << config.majorRadius
            << " MinorR: " << config.minorRadius
            << " Segments: " << config.majorSegments << "�" << config.minorSegments
            << (isSelected ? " [SELECTED]" : "") << std::endl;
    }

    // ==========================================
    // DESTRUCTOR
    // ==========================================
    ~Torus()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
};

#endif