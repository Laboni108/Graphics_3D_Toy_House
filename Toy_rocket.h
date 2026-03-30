#pragma once
#ifndef TOY_ROCKET_H
#define TOY_ROCKET_H

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "cube.h"
#include "cylinder.h"
#include "cone.h"

class ToyRocket
{
public:
    // ── palette ─────────────────────────────────────────────
    glm::vec3 bodyColor = glm::vec3(0.92f, 0.92f, 0.94f);
    glm::vec3 noseColor = glm::vec3(0.85f, 0.12f, 0.08f);
    glm::vec3 skirtColor = glm::vec3(0.85f, 0.12f, 0.08f);
    glm::vec3 finColor = glm::vec3(0.85f, 0.12f, 0.08f);
    glm::vec3 engineColor = glm::vec3(0.35f, 0.35f, 0.38f);
    glm::vec3 exhaustColor = glm::vec3(0.18f, 0.18f, 0.20f);
    glm::vec3 stripeColor = glm::vec3(0.10f, 0.18f, 0.55f);
    glm::vec3 windowRingCol = glm::vec3(0.72f, 0.72f, 0.76f);
    glm::vec3 windowColor = glm::vec3(0.22f, 0.55f, 1.00f);
    glm::vec3 rivetColor = glm::vec3(0.60f, 0.60f, 0.65f);

    // ── textures ─────────────────────────────────────────────
    //   texMetal     → body, engine bell, exhaust, rivet bands  (silver)
    //   texMetalRed  → nose cone, nose skirt, fins              (red)
    //   texMetalBlue → stripe ring, window ring, porthole       (blue)
    unsigned int texMetal = 0;
    unsigned int texMetalRed = 0;
    unsigned int texMetalBlue = 0;

    // ── interactive state ─────────────────────────────────────
    // These are OFFSETS added on top of whatever tx/ty/tz/ry
    // you pass into draw() — so your original position is safe.
    float offsetY = 0.0f;   // J moves up,  U moves down
    float offsetX = 0.0f;   // diagonal drift while flying
    float offsetZ = 0.0f;   // diagonal drift while flying
    float extraYaw = 0.0f;   // continuous spin around Y axis
    float tiltAngle = 0.0f;   // tilt forward (Z rotation) while ascending

    ToyRocket()
    {
        CylinderConfig bc; bc.radius = 1.0f;  bc.height = 5.0f;  bc.segments = 48;
        body = new Cylinder(bc);

        CylinderConfig sc; sc.radius = 1.0f;  sc.height = 1.0f;  sc.segments = 48;
        noseSkirt = new Cylinder(sc);

        CylinderConfig ec; ec.radius = 1.0f;  ec.height = 1.0f;  ec.segments = 48;
        engineBell = new Cylinder(ec);

        CylinderConfig xc; xc.radius = 0.45f; xc.height = 1.0f;  xc.segments = 48;
        exhaustPipe = new Cylinder(xc);

        CylinderConfig stc; stc.radius = 1.02f; stc.height = 1.88f; stc.segments = 48;
        stripeRing = new Cylinder(stc);

        CylinderConfig wrc; wrc.radius = 1.02f; wrc.height = 1.9f;  wrc.segments = 48;
        windowRing = new Cylinder(wrc);

        CylinderConfig rbc; rbc.radius = 1.03f; rbc.height = 2.0f;  rbc.segments = 48;
        rivetBandT = new Cylinder(rbc);
        rivetBandB = new Cylinder(rbc);

        ConeConfig nc; nc.baseRadius = 1.0f; nc.height = 2.5f; nc.segments = 48;
        noseCone = new Cone(nc);

        finL = new Cube(); finR = new Cube(); finB = new Cube(); winDot = new Cube();
    }

    ~ToyRocket()
    {
        delete body;       delete noseSkirt;  delete noseCone;
        delete engineBell; delete exhaustPipe;
        delete stripeRing; delete windowRing;
        delete rivetBandT; delete rivetBandB;
        delete finL; delete finR; delete finB; delete winDot;
    }

    // ============================================================
    //  handleInput — call every frame in update():
    //      toyRocket->handleInput(window, deltaTime);
    //
    //  J = rocket launches UP  + spins clockwise   + tilts forward
    //  U = rocket comes  DOWN  + spins back        + untilts
    //      (clamps at original position — won't go below start)
    // ============================================================
    void handleInput(GLFWwindow* window, float deltaTime)
    {
        const float moveSpeed = 3.0f;   // units per second (vertical)
        const float spinSpeed = 90.0f;  // degrees per second
        const float tiltMax = 20.0f;  // max tilt angle in degrees

        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS)
        {
            // Translate upward
            offsetY += moveSpeed * deltaTime;

            // Spin clockwise around Y
            extraYaw += spinSpeed * deltaTime;

            // Tilt slightly forward (looks like it's arcing)
            if (tiltAngle < tiltMax)
                tiltAngle += 30.0f * deltaTime;
        }

        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS)
        {
            // Translate downward — clamp so rocket can't go below origin
            offsetY -= moveSpeed * deltaTime;
            if (offsetY < 0.0f) offsetY = 0.0f;

            // Spin counter-clockwise
            extraYaw -= spinSpeed * deltaTime;

            // Untilt
            if (tiltAngle > 0.0f)
                tiltAngle -= 30.0f * deltaTime;
            if (tiltAngle < 0.0f) tiltAngle = 0.0f;
        }

        // Wrap yaw to [-360, 360]
        if (extraYaw > 360.f) extraYaw -= 360.f;
        if (extraYaw < -360.f) extraYaw += 360.f;
    }

    // ============================================================
    //  draw — call in drawScene() EXACTLY as before, position unchanged:
    //      toyRocket->draw(*ourShader, identity,
    //                      -4.1f, 0.55f, -4.5f,
    //                       0, 0, 0,
    //                       0.15f, 0.15f, 0.15f);
    //
    //  offsetY / extraYaw / tiltAngle are layered on top automatically.
    // ============================================================
    void draw(Shader& shader,
        glm::mat4 parentModel,
        float tx, float ty, float tz,
        float rx, float ry, float rz,
        float sx, float sy, float sz)
    {
        // Add interactive offsets on top of the caller's values
        glm::mat4 root = buildModel(parentModel,
            tx,
            ty + offsetY,   // ← vertical translation
            tz,
            rx,
            ry + extraYaw,  // ← spin
            rz + tiltAngle, // ← tilt (Z-roll arc)
            sx, sy, sz);    // scale unchanged
        drawParts(shader, root);
    }

private:
    Cylinder* body = nullptr;       Cylinder* noseSkirt = nullptr;
    Cylinder* engineBell = nullptr; Cylinder* exhaustPipe = nullptr;
    Cylinder* stripeRing = nullptr; Cylinder* windowRing = nullptr;
    Cylinder* rivetBandT = nullptr; Cylinder* rivetBandB = nullptr;
    Cone* noseCone = nullptr;
    Cube* finL = nullptr; Cube* finR = nullptr;
    Cube* finB = nullptr; Cube* winDot = nullptr;

    void drawParts(Shader& shader, glm::mat4 root)
    {
        const float bH = 5.0f;
        const float bR = 1.0f;
        const float bY0 = -bH * 0.5f;   // -2.5
        const float bY1 = bH * 0.5f;   // +2.5

        // 1. BODY — silver metal
        drawCyl(shader, root, body, texMetal, bodyColor,
            0, bY0, 0, 0, 0, 0, 1, 1, 1);

        // 2. NOSE SKIRT — red metal
        drawCyl(shader, root, noseSkirt, texMetalRed, skirtColor,
            0, bY1 + 0.25f, 0, 0, 0, 0, 1, 1, 1);

        // 3. NOSE CONE — red metal
        drawCone(shader, root, noseCone, texMetalRed, noseColor,
            0, bY1 + 0.5f + 1.4f, 0, 0, 0, 0, 1, 1, 1);

        // 4. STRIPE RING — blue metal (middle section)
        drawCyl(shader, root, stripeRing, texMetalBlue, stripeColor,
            0, bY0 + 1.2f, 0, 0, 0, 0, 1, 1, 1);

        // 5. WINDOW RING — blue metal
        drawCyl(shader, root, windowRing, texMetalBlue, windowRingCol,
            0, 0.8f, 0, 0, 0, 0, 1, 1, 1);

        // 6. PORTHOLE DOT — blue tint
        const float dotSz = 0.30f;
        drawCube(shader, root, winDot, texMetalBlue, windowColor,
            bR - 0.02f, 0.8f - dotSz * 0.5f, -dotSz * 0.5f,
            0, 0, 0, 0.05f, dotSz, dotSz);

        // 7. RIVET BANDS — silver metal
        drawCyl(shader, root, rivetBandT, texMetal, rivetColor,
            0, bY1 - 0.35f, 0, 0, 0, 0, 1, 1, 1);
        drawCyl(shader, root, rivetBandB, texMetal, rivetColor,
            0, bY0 + 0.35f, 0, 0, 0, 0, 1, 1, 1);

        // 8. ENGINE BELL — silver metal, flared
        drawCyl(shader, root, engineBell, texMetal, engineColor,
            0, bY0 - 0.35f, 0, 0, 0, 0, 1.45f, 1.0f, 1.45f);

        // 9. EXHAUST THROAT — dark tint
        drawCyl(shader, root, exhaustPipe, texMetal, exhaustColor,
            0, bY0 - 0.7f - 0.2f, 0, 0, 0, 0, 1, 1, 1);

        // 10. DELTA FINS — red metal, 120° apart
        const float finH = 1.8f, finDepth = 1.0f, finW = 0.10f;
        auto drawFin = [&](Cube* fin, float angleDeg)
            {
                glm::mat4 fp = glm::rotate(root, glm::radians(angleDeg), glm::vec3(0, 1, 0));
                drawCube(shader, fp, fin, texMetalRed, finColor,
                    bR, bY0, -finW * 0.5f,
                    0, 0, 0,
                    finDepth, finH, finW);
            };
        drawFin(finL, 0.f);
        drawFin(finR, 120.f);
        drawFin(finB, 240.f);
    }

    void drawCyl(Shader& s, glm::mat4 p, Cylinder* c, unsigned int tex, glm::vec3 col,
        float tx, float ty, float tz, float rx, float ry, float rz, float sx, float sy, float sz)
    {
        if (tex) c->drawTextured(s, p, tx, ty, tz, rx, ry, rz, sx, sy, sz, tex, col);
        else    c->draw(s, p, tx, ty, tz, rx, ry, rz, sx, sy, sz, col);
    }

    void drawCone(Shader& s, glm::mat4 p, Cone* c, unsigned int tex, glm::vec3 col,
        float tx, float ty, float tz, float rx, float ry, float rz, float sx, float sy, float sz)
    {
        if (tex) c->drawTextured(s, p, tx, ty, tz, rx, ry, rz, sx, sy, sz, tex, col);
        else    c->draw(s, p, tx, ty, tz, rx, ry, rz, sx, sy, sz, col);
    }

    void drawCube(Shader& s, glm::mat4 p, Cube* c, unsigned int tex, glm::vec3 col,
        float tx, float ty, float tz, float rx, float ry, float rz, float sx, float sy, float sz)
    {
        if (tex) c->drawTextured(s, p, tx, ty, tz, rx, ry, rz, sx, sy, sz, tex, col);
        else    c->draw(s, p, tx, ty, tz, rx, ry, rz, sx, sy, sz, col);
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
        return       glm::scale(rZ, glm::vec3(sx, sy, sz));
    }
};

#endif // TOY_ROCKET_H