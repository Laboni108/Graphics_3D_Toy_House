#pragma once
#ifndef BASKETBALL_H
#define BASKETBALL_H

#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include <vector>
#include <cmath>

class Basketball
{
public:
    unsigned int texBall = 0;
    glm::vec3 ballColor = glm::vec3(0.85f, 0.38f, 0.08f);  // classic orange

    float offsetZ = 0.0f;
    float spinAngle = 0.0f;
    float bouncePase = 0.0f;

    Basketball() { buildSphere(32, 32); }

    ~Basketball()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }

    void handleInput(GLFWwindow* window, float deltaTime)
    {
        const float rollSpeed = 2.5f;
        const float spinSpeed = 180.0f;

        if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS)
        {
            offsetZ -= rollSpeed * deltaTime;
            spinAngle += spinSpeed * deltaTime;
        }
        if (spinAngle > 360.f) spinAngle -= 360.f;
    }

    void draw(Shader& shader,
        glm::mat4 parentModel,
        float tx, float ty, float tz,
        float rx, float ry, float rz,
        float sx, float sy, float sz)
    {
        glm::mat4 m = buildModel(parentModel,
            tx, ty, tz + offsetZ,
            rx + spinAngle, ry, rz,
            sx, sy, sz);
        shader.setMat4("model", m);

        // ── orange tint: shader multiplies texture colour by material.diffuse ──
        // vec3(1,1,1) would show pure texture colour; orange shifts it warm.
        const glm::vec3 orangeTint(1.0f, 0.45f, 0.10f);

        if (texBall != 0)
        {
            shader.setVec3("material.ambient", orangeTint * 0.4f);
            shader.setVec3("material.diffuse", orangeTint);   // <-- FIX: was vec3(1.0f)
            shader.setVec3("material.specular", glm::vec3(0.2f));
            shader.setFloat("material.shininess", 16.0f);

            shader.setBool("useTexture", true);
            shader.setInt("texUnit", 0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texBall);

            glBindVertexArray(VAO);
            glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);

            glBindTexture(GL_TEXTURE_2D, 0);
            shader.setBool("useTexture", false);
        }
        else
        {
            shader.setVec3("material.ambient", ballColor * 0.3f);
            shader.setVec3("material.diffuse", ballColor);
            shader.setVec3("material.specular", glm::vec3(0.2f));
            shader.setFloat("material.shininess", 16.0f);
            shader.setBool("useTexture", false);

            glBindVertexArray(VAO);
            glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }
    }

private:
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    int indexCount = 0;

    void buildSphere(int stacks, int sectors)
    {
        std::vector<float>        verts;
        std::vector<unsigned int> idx;
        const float PI = 3.14159265359f;

        for (int i = 0; i <= stacks; ++i)
        {
            float phi = PI * i / stacks;
            float y = cosf(phi);
            float r = sinf(phi);
            for (int j = 0; j <= sectors; ++j)
            {
                float theta = 2.f * PI * j / sectors;
                float x = r * cosf(theta);
                float z = r * sinf(theta);
                verts.push_back(x); verts.push_back(y); verts.push_back(z);
                verts.push_back(x); verts.push_back(y); verts.push_back(z);
                verts.push_back((float)j / sectors);
                verts.push_back((float)i / stacks);
            }
        }
        for (int i = 0; i < stacks; ++i)
            for (int j = 0; j < sectors; ++j)
            {
                unsigned int a = i * (sectors + 1) + j, b = (i + 1) * (sectors + 1) + j;
                unsigned int c = (i + 1) * (sectors + 1) + j + 1, d = i * (sectors + 1) + j + 1;
                idx.push_back(a); idx.push_back(b); idx.push_back(d);
                idx.push_back(b); idx.push_back(c); idx.push_back(d);
            }
        indexCount = (int)idx.size();

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
        const int stride = 8 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
    }

    glm::mat4 buildModel(glm::mat4 parent,
        float tx, float ty, float tz,
        float rx, float ry, float rz,
        float sx, float sy, float sz)
    {
        glm::mat4 t = glm::translate(parent, glm::vec3(tx, ty, tz));
        glm::mat4 rX = glm::rotate(t, glm::radians(rx), glm::vec3(1, 0, 0));
        glm::mat4 rY = glm::rotate(rX, glm::radians(ry), glm::vec3(0, 1, 0));
        glm::mat4 rZ = glm::rotate(rY, glm::radians(rz), glm::vec3(0, 0, 1));
        return        glm::scale(rZ, glm::vec3(sx, sy, sz));
    }
};

#endif // BASKETBALL_H