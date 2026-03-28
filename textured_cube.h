//#pragma once
//// textured_cube.h
//// ============================================================
//// Box geometry with per-face UV coordinates.
////
//// Vertex layout  (8 floats per vertex):
////   location 0 : position   (3 floats)
////   location 1 : color      (3 floats)   -- tinted with texture
////   location 2 : texcoord   (2 floats)
////
//// UV mapping per face:
////   Top / Bottom  : u = x / w,  v = z / d
////   Front / Back  : u = x / w,  v = y / h
////   Left / Right  : u = z / d,  v = y / h
////
//// For a wing (wide X, thin Y, medium Z) the texture will
//// appear stretched across the large top/bottom face,
//// giving maximum coverage of the wing surface.
//// ============================================================
//
//#ifndef TEXTURED_CUBE_H
//#define TEXTURED_CUBE_H
//
//#include <glad/glad.h>
//#include <glm/glm.hpp>
//#include <vector>
//
//#include "cube.h"   // re-use CubeConfig
//
//class TexturedCube
//{
//public:
//    unsigned int VAO = 0, VBO = 0, EBO = 0;
//    CubeConfig   config;
//    int          indexCount = 0;
//
//    TexturedCube(CubeConfig cfg = CubeConfig())
//        : config(cfg)
//    {
//        setup();
//    }
//
//    void setup()
//    {
//        float w = config.scale.x / 2.0f;   // half-extents from origin
//        float h = config.scale.y / 2.0f;
//        float d = config.scale.z / 2.0f;
//        glm::vec3 c = config.color;
//
//        // 24 vertices (4 per face × 6 faces), 8 floats each:
//        //   px py pz  cr cg cb  us vt
//        std::vector<float> v = {
//            // ---- FRONT face  (z = -d, normal -Z) ----
//            -w, -h, -d,  c.r,c.g,c.b,  0.0f, 0.0f,
//             w, -h, -d,  c.r,c.g,c.b,  1.0f, 0.0f,
//             w,  h, -d,  c.r,c.g,c.b,  1.0f, 1.0f,
//            -w,  h, -d,  c.r,c.g,c.b,  0.0f, 1.0f,
//            // ---- BACK face   (z = +d, normal +Z) ----
//             w, -h,  d,  c.r,c.g,c.b,  0.0f, 0.0f,
//            -w, -h,  d,  c.r,c.g,c.b,  1.0f, 0.0f,
//            -w,  h,  d,  c.r,c.g,c.b,  1.0f, 1.0f,
//             w,  h,  d,  c.r,c.g,c.b,  0.0f, 1.0f,
//             // ---- LEFT face   (x = -w, normal -X) ----
//             -w, -h,  d,  c.r,c.g,c.b,  0.0f, 0.0f,
//             -w, -h, -d,  c.r,c.g,c.b,  1.0f, 0.0f,
//             -w,  h, -d,  c.r,c.g,c.b,  1.0f, 1.0f,
//             -w,  h,  d,  c.r,c.g,c.b,  0.0f, 1.0f,
//             // ---- RIGHT face  (x = +w, normal +X) ----
//              w, -h, -d,  c.r,c.g,c.b,  0.0f, 0.0f,
//              w, -h,  d,  c.r,c.g,c.b,  1.0f, 0.0f,
//              w,  h,  d,  c.r,c.g,c.b,  1.0f, 1.0f,
//              w,  h, -d,  c.r,c.g,c.b,  0.0f, 1.0f,
//              // ---- TOP face    (y = +h, normal +Y) ----
//              // u along X, v along Z — gives full coverage on wings
//              -w,  h, -d,  c.r,c.g,c.b,  0.0f, 0.0f,
//               w,  h, -d,  c.r,c.g,c.b,  1.0f, 0.0f,
//               w,  h,  d,  c.r,c.g,c.b,  1.0f, 1.0f,
//              -w,  h,  d,  c.r,c.g,c.b,  0.0f, 1.0f,
//              // ---- BOTTOM face (y = -h, normal -Y) ----
//              -w, -h,  d,  c.r,c.g,c.b,  0.0f, 0.0f,
//               w, -h,  d,  c.r,c.g,c.b,  1.0f, 0.0f,
//               w, -h, -d,  c.r,c.g,c.b,  1.0f, 1.0f,
//              -w, -h, -d,  c.r,c.g,c.b,  0.0f, 1.0f,
//        };
//
//        // Two triangles per face × 6 faces
//        std::vector<unsigned int> idx;
//        for (unsigned int f = 0; f < 6; f++)
//        {
//            unsigned int base = f * 4;
//            idx.push_back(base);     idx.push_back(base + 1); idx.push_back(base + 2);
//            idx.push_back(base + 2); idx.push_back(base + 3); idx.push_back(base);
//        }
//        indexCount = (int)idx.size();   // 36
//
//        glGenVertexArrays(1, &VAO);
//        glGenBuffers(1, &VBO);
//        glGenBuffers(1, &EBO);
//
//        glBindVertexArray(VAO);
//
//        glBindBuffer(GL_ARRAY_BUFFER, VBO);
//        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
//
//        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
//        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
//
//        const int stride = 8 * sizeof(float);
//        // location 0 : position
//        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
//        glEnableVertexAttribArray(0);
//        // location 1 : color
//        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
//        glEnableVertexAttribArray(1);
//        // location 2 : UV
//        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
//        glEnableVertexAttribArray(2);
//
//        glBindVertexArray(0);
//    }
//
//    void draw()
//    {
//        glBindVertexArray(VAO);
//        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
//        glBindVertexArray(0);
//    }
//
//    ~TexturedCube()
//    {
//        glDeleteVertexArrays(1, &VAO);
//        glDeleteBuffers(1, &VBO);
//        glDeleteBuffers(1, &EBO);
//    }
//};
//
//#endif // TEXTURED_CUBE_H