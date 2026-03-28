#pragma once
// texture_loader.h
// ============================================================
// Modular texture loading helper built on stb_image.
//
// Usage:
//   GLuint tex = loadTexture("body.jpg");
//   // ... bind and use in shader as usual
//   glDeleteTextures(1, &tex);   // cleanup
//
// Notes:
//   - Automatically flips images vertically (OpenGL UV origin
//     is bottom-left; most image files have top-left origin).
//   - Supports JPEG, PNG, BMP, TGA, PSD, GIF, HDR, PIC.
//   - Returns 0 on failure and prints an error message.
//   - Uses GL_REPEAT wrapping and GL_LINEAR_MIPMAP_LINEAR
//     filtering by default (best quality for solid bodies).
// ============================================================

#ifndef TEXTURE_LOADER_H
#define TEXTURE_LOADER_H

#include <glad/glad.h>
#include <iostream>

// stb_image is implemented in stb_image.cpp (single TU rule).
// Only declare the interface here.
#include "stb_image.h"

// ============================================================
// loadTexture
// Loads an image file from disk and uploads it to a new
// OpenGL texture object.  Returns the texture ID, or 0 on
// failure.
// ============================================================
inline GLuint loadTexture(const char* path)
{
    GLuint textureID = 0;
    glGenTextures(1, &textureID);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);   // OpenGL expects bottom-left origin
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);

    if (data)
    {
        GLenum format = GL_RGB;
        if (nrChannels == 1) format = GL_RED;
        else if (nrChannels == 3) format = GL_RGB;
        else if (nrChannels == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);

        // Upload pixel data
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
            format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        // Wrapping: repeat on both axes (good for tiled hull panels)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        // Filtering: trilinear for smooth results at any distance
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glBindTexture(GL_TEXTURE_2D, 0);

        std::cout << "[Texture]  Loaded: " << path
            << "  (" << width << "x" << height
            << ", " << nrChannels << "ch)" << std::endl;
    }
    else
    {
        std::cerr << "[Texture]  ERROR: failed to load '" << path << "'\n"
            << "           " << stbi_failure_reason() << std::endl;
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }

    stbi_image_free(data);
    return textureID;
}

#endif // TEXTURE_LOADER_H