#ifndef BOUNDARY_H
#define BOUNDARY_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "Cube.h"

class Boundary {
public:
    Cube cube;

    float roomWidth;
    float roomDepth;
    float roomHeight;
    float wallThickness;
    glm::vec3 wallColor;
    glm::vec3 floorColor;

    Boundary() {
        roomWidth = 10.0f;
        roomDepth = 10.0f;
        roomHeight = 4.0f;
        wallThickness = 0.1f;
        wallColor = glm::vec3(0.65f, 0.67f, 0.68f);
        floorColor = glm::vec3(0.75f, 0.65f, 0.55f);
    }

    Boundary(float width, float depth, float height,
        glm::vec3 wColor = glm::vec3(0.7f, 0.8f, 0.9f),
        glm::vec3 fColor = glm::vec3(0.5f, 0.5f, 0.5f))
    {
        roomWidth = width;
        roomDepth = depth;
        roomHeight = height;
        wallThickness = 0.1f;
        wallColor = wColor;
        floorColor = fColor;
    }

    // ---------------------------------------------------------------
    // Original colour draw methods — UNCHANGED
    // ---------------------------------------------------------------
    void drawFloor(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        cube.draw(shader, parentModel, -hw, 0.0f, -hd, 0, 0, 0,
            roomWidth, wallThickness, roomDepth, floorColor);
    }
    void drawBackWall(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        cube.draw(shader, parentModel, -hw, 0.0f, -hd, 0, 0, 0,
            roomWidth, roomHeight, wallThickness, wallColor);
    }
    void drawLeftWall(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        cube.draw(shader, parentModel, -hw, 0.0f, -hd, 0, 0, 0,
            wallThickness, roomHeight, roomDepth, wallColor);
    }
    void drawRightWall(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        cube.draw(shader, parentModel, hw - wallThickness, 0.0f, -hd, 0, 0, 0,
            wallThickness, roomHeight, roomDepth, wallColor);
    }
    void drawWalls(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        drawBackWall(shader, parentModel);
        drawLeftWall(shader, parentModel);
        drawRightWall(shader, parentModel);
    }
    void drawRoom(Shader& shader, glm::mat4 parentModel = glm::mat4(1.0f)) {
        drawFloor(shader, parentModel);
        drawWalls(shader, parentModel);
    }

    // ---------------------------------------------------------------
    // Textured draw methods — same positions/scales, adds texture IDs.
    // Pass 0 to fall back to solid colour for that surface.
    // ---------------------------------------------------------------
    void drawFloorTextured(Shader& shader, unsigned int floorTex,
        glm::mat4 parentModel = glm::mat4(1.0f))
    {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        if (floorTex)
            cube.drawTextured(shader, parentModel, -hw, 0.0f, -hd, 0, 0, 0,
                roomWidth, wallThickness, roomDepth,
                floorTex, floorColor);
        else
            drawFloor(shader, parentModel);
    }

    void drawBackWallTextured(Shader& shader, unsigned int wallTex,
        glm::mat4 parentModel = glm::mat4(1.0f))
    {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        if (wallTex)
            cube.drawTextured(shader, parentModel, -hw, 0.0f, -hd, 0, 0, 0,
                roomWidth, roomHeight, wallThickness,
                wallTex, wallColor);
        else
            drawBackWall(shader, parentModel);
    }

    void drawLeftWallTextured(Shader& shader, unsigned int wallTex,
        glm::mat4 parentModel = glm::mat4(1.0f))
    {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        if (wallTex)
            cube.drawTextured(shader, parentModel, -hw, 0.0f, -hd, 0, 0, 0,
                wallThickness, roomHeight, roomDepth,
                wallTex, wallColor);
        else
            drawLeftWall(shader, parentModel);
    }

    void drawRightWallTextured(Shader& shader, unsigned int wallTex,
        glm::mat4 parentModel = glm::mat4(1.0f))
    {
        float hw = roomWidth / 2.0f, hd = roomDepth / 2.0f;
        if (wallTex)
            cube.drawTextured(shader, parentModel, hw - wallThickness, 0.0f, -hd, 0, 0, 0,
                wallThickness, roomHeight, roomDepth,
                wallTex, wallColor);
        else
            drawRightWall(shader, parentModel);
    }

    // Convenience: draw entire room with textures in one call.
    void drawRoomTextured(Shader& shader,
        unsigned int floorTex,
        unsigned int wallTex,
        glm::mat4 parentModel = glm::mat4(1.0f))
    {
        drawFloorTextured(shader, floorTex, parentModel);
        drawBackWallTextured(shader, wallTex, parentModel);
        drawLeftWallTextured(shader, wallTex, parentModel);
        drawRightWallTextured(shader, wallTex, parentModel);
    }
};

#endif