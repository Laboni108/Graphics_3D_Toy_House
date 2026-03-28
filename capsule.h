// capsule.h
#ifndef CAPSULE_H
#define CAPSULE_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <iostream>
#include <cmath>

// ==========================================
// CAPSULE CONFIGURATION
// ==========================================
struct CapsuleConfig {
    glm::vec3 position;
    glm::vec3 rotation;
    float radius;
    float height;  // Total height including caps
    glm::vec3 color;
    int segments;  // For smoothness (more = smoother)
    int rings;     // For cap smoothness

    CapsuleConfig()
        : position(0.0f, 0.0f, 0.0f)
        , rotation(0.0f, 0.0f, 0.0f)
        , radius(1.0f)
        , height(3.0f)
        , color(1.0f, 1.0f, 1.0f)
        , segments(32)  // Default 32 segments for smooth capsule
        , rings(16)     // Default 16 rings for smooth caps
    {
    }
};

// ==========================================
// CAPSULE CLASS
// ==========================================
class Capsule
{
public:
    unsigned int VAO, VBO, EBO;
    CapsuleConfig config;
    int indexCount;
    bool isSelected;

    Capsule(CapsuleConfig cfg = CapsuleConfig())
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

        float radius = config.radius;
        float height = config.height;
        int segments = config.segments;
        int rings = config.rings;
        glm::vec3 c = config.color;

        // Calculate cylinder height (total height minus two hemisphere radii)
        float cylinderHeight = height - 2.0f * radius;
        if (cylinderHeight < 0.0f) cylinderHeight = 0.0f;  // Prevent negative height
        float halfCylinderHeight = cylinderHeight / 2.0f;

        // ==========================================
        // GENERATE VERTICES
        // ==========================================

        // --- TOP CAP (Hemisphere) ---
        for (int ring = 0; ring <= rings / 2; ring++)
        {
            float theta = 3.14159265359f * ring / rings;  // 0 to PI/2 (top to equator)
            float sinTheta = sin(theta);
            float cosTheta = cos(theta);

            for (int segment = 0; segment <= segments; segment++)
            {
                float phi = 2.0f * 3.14159265359f * segment / segments;  // 0 to 2*PI (around)
                float sinPhi = sin(phi);
                float cosPhi = cos(phi);

                // Spherical to Cartesian conversion
                float x = radius * cosPhi * sinTheta;
                float y = radius * cosTheta + halfCylinderHeight;  // Offset by cylinder height
                float z = radius * sinPhi * sinTheta;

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

        // --- BOTTOM CAP (Hemisphere) ---
        for (int ring = rings / 2; ring <= rings; ring++)
        {
            float theta = 3.14159265359f * ring / rings;  // PI/2 to PI (equator to bottom)
            float sinTheta = sin(theta);
            float cosTheta = cos(theta);

            for (int segment = 0; segment <= segments; segment++)
            {
                float phi = 2.0f * 3.14159265359f * segment / segments;  // 0 to 2*PI (around)
                float sinPhi = sin(phi);
                float cosPhi = cos(phi);

                // Spherical to Cartesian conversion
                float x = radius * cosPhi * sinTheta;
                float y = radius * cosTheta - halfCylinderHeight;  // Offset by cylinder height
                float z = radius * sinPhi * sinTheta;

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

        for (int ring = 0; ring < rings; ring++)
        {
            for (int segment = 0; segment < segments; segment++)
            {
                int current = ring * (segments + 1) + segment;
                int next = current + segments + 1;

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

    // Translate (Move) the capsule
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

    // Rotate the capsule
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

    // Scale the capsule
    void Scale(float deltaTime, bool increase)
    {
        float scaleSpeed = 1.0f * deltaTime;
        if (!increase)
            scaleSpeed = -scaleSpeed;

        config.radius += scaleSpeed;
        config.height += scaleSpeed;

        // Keep minimum scale (height must be at least 2*radius for proper capsule)
        if (config.radius < 0.1f) config.radius = 0.1f;
        if (config.height < 2.0f * config.radius) config.height = 2.0f * config.radius;

        // Keep maximum scale reasonable
        if (config.radius > 10.0f) config.radius = 10.0f;
        if (config.height > 20.0f) config.height = 20.0f;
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
    void SetRadius(float r) { config.radius = r; }
    void SetHeight(float h) { config.height = h; }
    void SetColor(glm::vec3 col) { config.color = col; }
    void SetSegments(int seg) { config.segments = seg; }
    void SetRings(int r) { config.rings = r; }
    void Select() { isSelected = true; }
    void Deselect() { isSelected = false; }

    // ==========================================
    // DRAW CAPSULE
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
        std::cout << "Capsule " << id << ": Pos(" << config.position.x << ", "
            << config.position.y << ", " << config.position.z << ") "
            << "Radius: " << config.radius
            << " Height: " << config.height
            << " Segments: " << config.segments
            << " Rings: " << config.rings
            << (isSelected ? " [SELECTED]" : "") << std::endl;
    }

    // ==========================================
    // DESTRUCTOR
    // ==========================================
    ~Capsule()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
};

#endif#pragma once
