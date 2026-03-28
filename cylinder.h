#pragma once
// cylinder.h
#ifndef CYLINDER_H
#define CYLINDER_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <iostream>
#include <cmath>

// ==========================================
// CYLINDER CONFIGURATION
// ==========================================
struct CylinderConfig {
    glm::vec3 position;
    glm::vec3 rotation;
    float radius;
    float height;
    glm::vec3 color;
    int segments;  // For smoothness (more = smoother)

    CylinderConfig()
        : position(0.0f, 0.0f, 0.0f)
        , rotation(0.0f, 0.0f, 0.0f)
        , radius(1.0f)
        , height(2.0f)
        , color(1.0f, 1.0f, 1.0f)
        , segments(32) {
    }  // Default 32 segments for smooth cylinder
};

// ==========================================
// CYLINDER CLASS
// ==========================================
class Cylinder
{
public:
    unsigned int VAO, VBO, EBO;
    CylinderConfig config;
    int indexCount;
    bool isSelected;

    Cylinder(CylinderConfig cfg = CylinderConfig())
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
        float halfHeight = height / 2.0f;
        int segments = config.segments;
        glm::vec3 c = config.color;

        // ==========================================
        // GENERATE VERTICES
        // ==========================================

        // Top center vertex
        vertices.push_back(0.0f);  vertices.push_back(halfHeight);  vertices.push_back(0.0f);
        vertices.push_back(c.x);   vertices.push_back(c.y);         vertices.push_back(c.z);

        // Bottom center vertex
        vertices.push_back(0.0f);  vertices.push_back(-halfHeight); vertices.push_back(0.0f);
        vertices.push_back(c.x);   vertices.push_back(c.y);         vertices.push_back(c.z);

        // Top ring vertices
        for (int i = 0; i < segments; i++)
        {
            float angle = 2.0f * 3.14159265359f * i / segments;
            float x = radius * cos(angle);
            float z = radius * sin(angle);

            vertices.push_back(x);             vertices.push_back(halfHeight);  vertices.push_back(z);
            vertices.push_back(c.x);           vertices.push_back(c.y);         vertices.push_back(c.z);
        }

        // Bottom ring vertices
        for (int i = 0; i < segments; i++)
        {
            float angle = 2.0f * 3.14159265359f * i / segments;
            float x = radius * cos(angle);
            float z = radius * sin(angle);

            vertices.push_back(x);              vertices.push_back(-halfHeight); vertices.push_back(z);
            vertices.push_back(c.x);            vertices.push_back(c.y);         vertices.push_back(c.z);
        }

        // ==========================================
        // GENERATE INDICES
        // ==========================================

        // Top cap (triangles from center to ring)
        for (int i = 0; i < segments; i++)
        {
            indices.push_back(0);  // Top center
            indices.push_back(2 + i);  // Current top ring vertex
            indices.push_back(2 + (i + 1) % segments);  // Next top ring vertex
        }

        // Bottom cap (triangles from center to ring)
        for (int i = 0; i < segments; i++)
        {
            indices.push_back(1);  // Bottom center
            indices.push_back(2 + segments + (i + 1) % segments);  // Next bottom ring vertex
            indices.push_back(2 + segments + i);  // Current bottom ring vertex
        }

        // Side walls (quads made of 2 triangles each)
        for (int i = 0; i < segments; i++)
        {
            int current = 2 + i;
            int next = 2 + (i + 1) % segments;
            int currentBottom = 2 + segments + i;
            int nextBottom = 2 + segments + (i + 1) % segments;

            // First triangle
            indices.push_back(current);
            indices.push_back(next);
            indices.push_back(currentBottom);

            // Second triangle
            indices.push_back(next);
            indices.push_back(nextBottom);
            indices.push_back(currentBottom);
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

    // Translate (Move) the cylinder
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

    // Rotate the cylinder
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

    // Scale the cylinder
    void Scale(float deltaTime, bool increase)
    {
        float scaleSpeed = 1.0f * deltaTime;
        if (!increase)
            scaleSpeed = -scaleSpeed;

        config.radius += scaleSpeed;
        config.height += scaleSpeed;

        // Keep minimum scale
        if (config.radius < 0.1f) config.radius = 0.1f;
        if (config.height < 0.1f) config.height = 0.1f;

        // Keep maximum scale reasonable
        if (config.radius > 10.0f) config.radius = 10.0f;
        if (config.height > 10.0f) config.height = 10.0f;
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
    void Select() { isSelected = true; }
    void Deselect() { isSelected = false; }

    // ==========================================
    // DRAW CYLINDER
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
        std::cout << "Cylinder " << id << ": Pos(" << config.position.x << ", "
            << config.position.y << ", " << config.position.z << ") "
            << "Radius: " << config.radius
            << " Height: " << config.height
            << (isSelected ? " [SELECTED]" : "") << std::endl;
    }

    // ==========================================
    // DESTRUCTOR
    // ==========================================
    ~Cylinder()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }
};

#endif