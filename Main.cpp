#include "shader.h"
#include "basic_camera.h"
#include "Cube.h"
#include "cone.h"
#include "capsule.h"
#include "cylinder.h"
#include "pyramid.h"
#include "sphere.h"
#include "torus.h"
#include "stb_image.h"
#include "texture_loader.h"
#include "textured_capsule.h"
#include "textured_cube.h"
#include "textured_sphere.h"
#include "Bed.h"
#include "BedsideTable.h"
#include "Boundary.h"
#include "toy_rocket.h"
#include "Basketball.h"
#include "Boilerplate.h"
#include "Lamp.h"
#include "Window.h"

#include <iostream>
using namespace std;

void processInput(GLFWwindow* window, float deltaTime);

// ── Settings ─────────────────────────────────────────────────
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 960;

// ── Camera ───────────────────────────────────────────────────
BasicCamera camera(glm::vec3(0.0f, 1.5f, 5.0f));

// ── State variables ──────────────────────────────────────────
bool  lightOn = true;
bool  fanOn = false;
float fanAngle = 0.0f;
bool  doorOpen = false;
float doorAngle = 0.0f;
bool  birdView = false;
float lampRotation = 0.0f;
float lampSwingAngle = 0.0f;
float orbitAngle = 1.0f;

// ── Lighting toggles ─────────────────────────────────────────
bool directionalLightOn = true;
bool pointLightOn = true;
bool spotLightOn = true;
bool ambientOn = true;
bool diffuseOn = true;
bool specularOn = true;

// ── Focus / fullscreen viewport ──────────────────────────────
// Viewport indices:
//   0 = top-left  (isometric)
//   1 = top-right (bird's eye)
//   2 = bottom-left (front)
//   3 = bottom-right (user camera / demo)  ← ENTER toggles this
bool fullscreenMode = false;
int  focusedViewport = 3;   // always focus the demo pane

// ── Object instances ─────────────────────────────────────────
Shader* ourShader = nullptr;
Cube* cube = nullptr;
Boundary* room = nullptr;
Bed* masterBed = nullptr;
Bed* guestBed = nullptr;
BedsideTable* bedsideTable = nullptr;
Lamp* ceilingLamp = nullptr;
Lamp* bedsideLamp = nullptr;
Window* bedroomWindow = nullptr;
ToyRocket* toyRocket = nullptr;
Basketball* basketball = nullptr;

// ── Texture IDs ──────────────────────────────────────────────
unsigned int texFloor = 0;
unsigned int texWall = 0;
unsigned int texMattress = 0;
unsigned int texWood = 0;
unsigned int texMetal = 0;
unsigned int texShade = 0;
unsigned int texDoor = 0;
unsigned int texMetalRed = 0;
unsigned int texMetalBlue = 0;
unsigned int texBall = 0;

// ─────────────────────────────────────────────────────────────
void printUsage()
{
    cout << "=== CAMERA CONTROLS ===" << endl;
    cout << "W/S/A/D      - Move camera" << endl;
    cout << "E/R          - Move up/down" << endl;
    cout << "X/Y/Z        - Pitch/Yaw/Roll  (Shift = reverse)" << endl;
    cout << "F            - Orbit camera" << endl;
    cout << "B            - Bird's eye view" << endl;
    cout << endl;
    cout << "=== OBJECT CONTROLS ===" << endl;
    cout << "G            - Toggle ceiling fan" << endl;
    cout << "H            - Rotate ceiling lamp" << endl;
    cout << "P            - Swing ceiling lamp" << endl;
    cout << "SPACE        - Toggle door" << endl;
    cout << "J            - Rocket launch (move up + spin)" << endl;
    cout << "U            - Rocket return (move down + spin)" << endl;
    cout << "LEFT_CTRL    - Basketball roll forward" << endl;
    cout << "LEFT_ALT     - Basketball roll backward" << endl;
    cout << endl;
    cout << "=== LIGHT TYPE CONTROLS ===" << endl;
    cout << "1            - Toggle Directional Light" << endl;
    cout << "2            - Toggle Point Lights" << endl;
    cout << "3            - Toggle Spot Light" << endl;
    cout << endl;
    cout << "=== LIGHT COMPONENT CONTROLS ===" << endl;
    cout << "5            - Toggle Ambient" << endl;
    cout << "6            - Toggle Diffuse" << endl;
    cout << "7            - Toggle Specular" << endl;
    cout << endl;
    cout << "=== VIEWPORT ===" << endl;
    cout << "ENTER        - Toggle demo pane fullscreen" << endl;
    cout << endl;
    cout << "ESC          - Exit" << endl;
}

// ─────────────────────────────────────────────────────────────
void setup()
{
    ourShader = new Shader("vertexShader.vs", "fragmentShader.fs");
    cube = new Cube();
    room = new Boundary();

    masterBed = new Bed(2.5f, 2.2f, 0.8f,
        glm::vec3(1.0f, 0.45f, 0.6f),  // pink mattress tint
        glm::vec3(0.45f, 0.25f, 0.15f));

    guestBed = new Bed(2.0f, 1.8f, 0.8f,
        glm::vec3(0.9f, 0.92f, 0.95f),
        glm::vec3(0.55f, 0.35f, 0.18f));

    bedsideTable = new BedsideTable(0.6f, 0.6f, 0.45f,
        glm::vec3(0.35f, 0.25f, 0.18f));

    ceilingLamp = new Lamp();
    bedsideLamp = new Lamp();
    bedroomWindow = new Window();

    toyRocket = new ToyRocket();
    texMetal = loadTexture("metal.jpg");
    texMetalRed = loadTexture("metal_red.jpg");
    texMetalBlue = loadTexture("metal_blue.jpg");
    toyRocket->texMetal = texMetal;
    toyRocket->texMetalRed = texMetalRed;
    toyRocket->texMetalBlue = texMetalBlue;

    basketball = new Basketball();
    texBall = loadTexture("basketball.jpg");
    basketball->texBall = texBall;

    texFloor = loadTexture("wood_floor.jpg");
    texWall = loadTexture("wall_paint.jpg");
    texMattress = loadTexture("bed_linen.jpg");
    texWood = loadTexture("wood_dark.jpg");
    texShade = loadTexture("lamp_shade.jpg");
    texDoor = loadTexture("door_wood.jpg");

    auto check = [](unsigned int id, const char* name) {
        if (id == 0) cout << "[Texture] NOT FOUND: " << name << endl;
        else         cout << "[Texture] OK: " << name << " (ID " << id << ")" << endl;
        };
    check(texFloor, "wood_floor.jpg");
    check(texWall, "wall_paint.jpg");
    check(texMattress, "bed_linen.jpg");
    check(texWood, "wood_dark.jpg");
    check(texMetal, "metal.jpg");
    check(texMetalRed, "metal_red.jpg");
    check(texMetalBlue, "metal_blue.jpg");
    check(texShade, "lamp_shade.jpg");
    check(texDoor, "door_wood.jpg");
    check(texBall, "basketball.jpg");

    printUsage();
}

// ─────────────────────────────────────────────────────────────
void setupLighting(Shader& shader, glm::vec3 viewPos)
{
    shader.setVec3("viewPos", viewPos);

    shader.setBool("directionalLightOn", directionalLightOn);
    shader.setBool("pointLightOn", pointLightOn);
    shader.setBool("spotLightOn", spotLightOn);
    shader.setBool("ambientOn", ambientOn);
    shader.setBool("diffuseOn", diffuseOn);
    shader.setBool("specularOn", specularOn);

    shader.setVec3("directionalLight.direction", glm::vec3(1.0f, -0.3f, 0.2f));
    shader.setVec3("directionalLight.ambient", glm::vec3(0.2f, 0.2f, 0.25f));
    shader.setVec3("directionalLight.diffuse", glm::vec3(0.8f, 0.8f, 0.7f));
    shader.setVec3("directionalLight.specular", glm::vec3(0.5f, 0.5f, 0.4f));

    shader.setVec3("pointLights[0].position", glm::vec3(0.0f, 3.2f, 0.0f));
    shader.setVec3("pointLights[0].ambient", glm::vec3(0.1f, 0.1f, 0.08f));
    shader.setVec3("pointLights[0].diffuse", glm::vec3(0.8f, 0.75f, 0.6f));
    shader.setVec3("pointLights[0].specular", glm::vec3(0.5f, 0.5f, 0.4f));
    shader.setFloat("pointLights[0].k_c", 1.0f);
    shader.setFloat("pointLights[0].k_l", 0.09f);
    shader.setFloat("pointLights[0].k_q", 0.032f);

    shader.setVec3("pointLights[1].position", glm::vec3(-1.5f, 1.5f, -1.5f));
    shader.setVec3("pointLights[1].ambient", glm::vec3(0.08f, 0.08f, 0.1f));
    shader.setVec3("pointLights[1].diffuse", glm::vec3(0.7f, 0.65f, 0.55f));
    shader.setVec3("pointLights[1].specular", glm::vec3(0.4f, 0.4f, 0.35f));
    shader.setFloat("pointLights[1].k_c", 1.0f);
    shader.setFloat("pointLights[1].k_l", 0.09f);
    shader.setFloat("pointLights[1].k_q", 0.032f);

    shader.setVec3("pointLights[2].position", glm::vec3(3.0f, 2.5f, 2.5f));
    shader.setVec3("pointLights[2].ambient", glm::vec3(0.08f, 0.08f, 0.1f));
    shader.setVec3("pointLights[2].diffuse", glm::vec3(0.5f, 0.5f, 0.6f));
    shader.setVec3("pointLights[2].specular", glm::vec3(0.3f, 0.3f, 0.4f));
    shader.setFloat("pointLights[2].k_c", 1.0f);
    shader.setFloat("pointLights[2].k_l", 0.09f);
    shader.setFloat("pointLights[2].k_q", 0.032f);

    shader.setVec3("pointLights[3].position", glm::vec3(-2.0f, 2.5f, 2.5f));
    shader.setVec3("pointLights[3].ambient", glm::vec3(0.08f, 0.08f, 0.1f));
    shader.setVec3("pointLights[3].diffuse", glm::vec3(0.5f, 0.5f, 0.6f));
    shader.setVec3("pointLights[3].specular", glm::vec3(0.3f, 0.3f, 0.4f));
    shader.setFloat("pointLights[3].k_c", 1.0f);
    shader.setFloat("pointLights[3].k_l", 0.09f);
    shader.setFloat("pointLights[3].k_q", 0.032f);

    shader.setVec3("spotLight.position", glm::vec3(-2.0f, 2.0f, -1.5f));
    shader.setVec3("spotLight.direction", glm::vec3(0.2f, -0.5f, -0.5f));
    shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(20.0f)));
    shader.setVec3("spotLight.ambient", glm::vec3(0.05f, 0.05f, 0.05f));
    shader.setVec3("spotLight.diffuse", glm::vec3(0.9f, 0.85f, 0.75f));
    shader.setVec3("spotLight.specular", glm::vec3(0.6f, 0.6f, 0.5f));
    shader.setFloat("spotLight.k_c", 1.0f);
    shader.setFloat("spotLight.k_l", 0.07f);
    shader.setFloat("spotLight.k_q", 0.017f);

    shader.setBool("isEmissive", false);
}

// ─────────────────────────────────────────────────────────────
void update(GLFWwindow* window, float deltaTime)
{
    processInput(window, deltaTime);

    if (fanOn) {
        fanAngle += 200.0f * deltaTime;
        if (fanAngle > 360.0f) fanAngle -= 360.0f;
    }

    if (doorOpen && doorAngle < 90.0f) doorAngle += 100.0f * deltaTime;
    if (!doorOpen && doorAngle > 0.0f)  doorAngle -= 100.0f * deltaTime;

    toyRocket->handleInput(window, deltaTime);
    basketball->handleInput(window, deltaTime);
}

// ─────────────────────────────────────────────────────────────
void drawScene(Shader& shader, glm::mat4 identity)
{
    room->drawRoomTextured(shader, texFloor, texWall, identity);

    bedroomWindow->draw(shader, identity, -4.95f, 1.5f, 0.0f, 0.0f, 90.0f, 0.0f);

    masterBed->drawTextured(shader, identity,
        -1.5f, 0.0f, 1.5f, 0.0f, 0.0f, 0.0f,
        texMattress, texWood);

    bedsideTable = new BedsideTable(0.5f, 0.4f, 0.6f,
        glm::vec3(0.55f, 0.35f, 0.18f));
    bedsideTable->drawTextured(shader, identity,
        -2.1f, 0.0f, 1.5f, 0.0f, 0.0f, 0.0f,
        texWood, texWood);

    // ── Ceiling fan ──────────────────────────────────────────
    Cube* drawCube = new Cube();
    glm::mat4 fanBase = glm::translate(identity, glm::vec3(0.0f, 3.5f, 0.0f));
    drawCube->draw(shader, fanBase,
        -0.1f, 0.0f, -0.1f, 0.0f, fanAngle, 0.0f,
        0.2f, 0.5f, 0.2f, glm::vec3(0.15f, 0.15f, 0.18f));

    glm::vec3 bladeColor = glm::vec3(0.92f, 0.9f, 0.85f);
    glm::mat4 bladeCenter = glm::rotate(fanBase,
        glm::radians(fanAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    drawCube->draw(shader, bladeCenter, 0.0f, 0.0f, 0.1f, 0, 0, 0, 0.2f, 0.05f, 1.5f, bladeColor);
    drawCube->draw(shader, bladeCenter, 0.1f, 0.0f, 0.0f, 0, 90, 0, 0.2f, 0.05f, 1.5f, bladeColor);
    drawCube->draw(shader, bladeCenter, 0.0f, 0.0f, -0.1f, 0, 180, 0, 0.2f, 0.05f, 1.5f, bladeColor);
    drawCube->draw(shader, bladeCenter, -0.1f, 0.0f, 0.0f, 0, 270, 0, 0.2f, 0.05f, 1.5f, bladeColor);
    delete drawCube;

    // ── Door ─────────────────────────────────────────────────
    glm::vec3 doorFramePos = glm::vec3(2.5f, 0.0f, -5.0f);
    glm::vec3 frameColor = glm::vec3(0.22f, 0.12f, 0.06f);
    glm::vec3 doorColor = glm::vec3(0.45f, 0.28f, 0.15f);
    glm::vec3 handleColor = glm::vec3(0.72f, 0.58f, 0.20f);

    Cube* doorCube = new Cube();
    doorCube->draw(shader, identity,
        doorFramePos.x - 0.1f, 2.5f, doorFramePos.z,
        0, 0, 0, 1.3f, 0.2f, 0.15f, frameColor);
    doorCube->draw(shader, identity,
        doorFramePos.x - 0.1f, 0.0f, doorFramePos.z,
        0, 0, 0, 0.1f, 2.7f, 0.15f, frameColor);
    doorCube->draw(shader, identity,
        doorFramePos.x + 1.1f, 0.0f, doorFramePos.z,
        0, 0, 0, 0.1f, 2.7f, 0.15f, frameColor);

    glm::mat4 doorHinge = glm::translate(identity, doorFramePos);
    if (texDoor)
        doorCube->drawTextured(shader, doorHinge,
            1.0f, 0.0f, 0.0f, 0.0f, -doorAngle, 0.0f,
            1.0f, 2.5f, 0.1f, texDoor, doorColor);
    else
        doorCube->draw(shader, doorHinge,
            1.0f, 0.0f, 0.0f, 0.0f, -doorAngle, 0.0f,
            1.0f, 2.5f, 0.1f, doorColor);

    glm::mat4 handleT = glm::rotate(doorHinge,
        glm::radians(-doorAngle), glm::vec3(0, 1, 0));
    doorCube->draw(shader, handleT,
        0.2f, 1.2f, 0.15f, 0, 0, 90,
        0.3f, 0.05f, 0.05f, handleColor);
    delete doorCube;

    ceilingLamp->drawTextured(shader, identity,
        1.5f, 4.0f, 1.0f,
        lampRotation, lampSwingAngle,
        texShade, texMetal);

    toyRocket->draw(*ourShader, identity,
        -4.1f, 0.55f, -4.5f,
        0.0f, 0.0f, 0.0f,
        0.15f, 0.15f, 0.15f);

    basketball->draw(*ourShader, identity,
        -3.4f, 0.44f, 2.5f,
        0.0f, 0.0f, 0.0f,
        0.22f, 0.22f, 0.22f);
}

// ─────────────────────────────────────────────────────────────
// Helper: compute viewport rect for a given pane index.
// In fullscreen mode the focused pane fills the entire window.
// ─────────────────────────────────────────────────────────────
struct VP { int x, y, w, h; };

VP getViewport(int index, int W, int H)
{
    if (fullscreenMode && index == focusedViewport)
        return { 0, 0, W, H };

    int hw = W / 2, hh = H / 2;
    // 0=top-left  1=top-right  2=bottom-left  3=bottom-right
    VP table[4] = {
        { 0,  hh, hw, hh },
        { hw, hh, hw, hh },
        { 0,  0,  hw, hh },
        { hw, 0,  hw, hh },
    };
    return table[index];
}

// ─────────────────────────────────────────────────────────────
void render()
{
    ourShader->use();
    glm::mat4 identity = glm::mat4(1.0f);

    int W = SCR_WIDTH, H = SCR_HEIGHT;

    // ── Define all 4 panes ───────────────────────────────────
    // Each entry: { cameraPos/view lambda, projection fov }
    // We iterate and skip panes hidden by fullscreen mode.

    struct Pane {
        int index;
        glm::vec3 camPos;
        glm::mat4 view;
        float fov;
    };

    glm::vec3 isoPos = glm::vec3(12.0f, 10.0f, 12.0f);
    glm::vec3 topPos = glm::vec3(0.f, 15.f, 0.01f);
    glm::vec3 frontPos = glm::vec3(0.f, 2.f, 10.f);
    glm::vec3 camPos = camera.Position;

    Pane panes[4] = {
        // 0 — top-left: isometric
        { 0, isoPos,
          glm::lookAt(isoPos, glm::vec3(0,1,0), glm::vec3(0,1,0)),
          45.f },
          // 1 — top-right: bird's eye
          { 1, topPos,
            glm::lookAt(topPos, glm::vec3(0,0,0), glm::vec3(0,0,-1)),
            45.f },
            // 2 — bottom-left: front
            { 2, frontPos,
              glm::lookAt(frontPos, glm::vec3(0,1,-2), glm::vec3(0,1,0)),
              45.f },
              // 3 — bottom-right: user camera (demo pane)
              { 3, camPos,
                camera.GetViewMatrix(),
                camera.Zoom },
    };

    for (auto& p : panes)
    {
        // In fullscreen mode, skip every pane except the focused one
        if (fullscreenMode && p.index != focusedViewport)
            continue;

        VP vp = getViewport(p.index, W, H);
        float aspect = (float)vp.w / (float)vp.h;

        glViewport(vp.x, vp.y, vp.w, vp.h);
        glScissor(vp.x, vp.y, vp.w, vp.h);
        glEnable(GL_SCISSOR_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);

        glm::mat4 proj = glm::perspective(glm::radians(p.fov), aspect, 0.1f, 100.f);
        ourShader->setMat4("projection", proj);
        ourShader->setMat4("view", p.view);
        setupLighting(*ourShader, p.camPos);
        drawScene(*ourShader, identity);
    }

    glDisable(GL_SCISSOR_TEST);
}

// ─────────────────────────────────────────────────────────────
void cleanup()
{
    delete ourShader;
    delete cube;
    delete room;
    delete masterBed;
    delete guestBed;
    delete bedsideTable;
    delete ceilingLamp;
    delete bedsideLamp;
    delete bedroomWindow;
    delete toyRocket;
    delete basketball;

    glDeleteTextures(1, &texFloor);
    glDeleteTextures(1, &texWall);
    glDeleteTextures(1, &texMattress);
    glDeleteTextures(1, &texWood);
    glDeleteTextures(1, &texMetal);
    glDeleteTextures(1, &texMetalRed);
    glDeleteTextures(1, &texMetalBlue);
    glDeleteTextures(1, &texShade);
    glDeleteTextures(1, &texDoor);
    glDeleteTextures(1, &texBall);
}

// ─────────────────────────────────────────────────────────────
int main()
{
    Application app(SCR_WIDTH, SCR_HEIGHT, "Bedroom Scene");
    if (!app.initialize()) return -1;

    GLFWwindow* window = app.getWindow();

    app.run(
        []() { setup(); },
        [window](float deltaTime) { update(window, deltaTime); },
        []() { render(); }
    );

    cleanup();
    return 0;
}

// ─────────────────────────────────────────────────────────────
void processInput(GLFWwindow* window, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // ── ENTER — toggle demo pane fullscreen ──────────────────
    static bool enterPressed = false;
    if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS && !enterPressed)
    {
        fullscreenMode = !fullscreenMode;
        cout << (fullscreenMode ? "[View] Demo pane fullscreen ON"
            : "[View] Returned to split view") << endl;
        enterPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_RELEASE)
        enterPressed = false;

    // ── Camera movement ──────────────────────────────────────
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camera.ProcessKeyboard(UP, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) camera.ProcessKeyboard(DOWN, deltaTime);

    // Pitch / Yaw / Roll
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        float dir = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? -1.f : 1.f;
        camera.ProcessPitch(dir * 30.0f * deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS) {
        float dir = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? -1.f : 1.f;
        camera.ProcessYaw(dir * 30.0f * deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        float dir = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? -1.f : 1.f;
        camera.ProcessRoll(dir * 30.0f * deltaTime);
    }

    // Fan (G)
    static bool gPressed = false;
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !gPressed) {
        fanOn = !fanOn; gPressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE) gPressed = false;

    // Lamp rotation (H)
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) {
        lampRotation += 100.0f * deltaTime;
        if (lampRotation > 360.0f) lampRotation -= 360.0f;
    }

    // Lamp swing (P)
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) {
        lampSwingAngle += 50.0f * deltaTime;
        if (lampSwingAngle > 30.0f) lampSwingAngle = 30.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_RELEASE && lampSwingAngle > 0.0f) {
        lampSwingAngle -= 50.0f * deltaTime;
        if (lampSwingAngle < 0.0f) lampSwingAngle = 0.0f;
    }

    // Door (SPACE)
    static bool spacePressed = false;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !spacePressed) {
        doorOpen = !doorOpen; spacePressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE) spacePressed = false;

    // ── Lighting toggles ──────────────────────────────────────
    static bool key1Pressed = false;
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && !key1Pressed) {
        directionalLightOn = !directionalLightOn;
        cout << "Directional Light: " << (directionalLightOn ? "ON" : "OFF") << endl;
        key1Pressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_RELEASE) key1Pressed = false;

    static bool key2Pressed = false;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && !key2Pressed) {
        pointLightOn = !pointLightOn;
        cout << "Point Lights: " << (pointLightOn ? "ON" : "OFF") << endl;
        key2Pressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_RELEASE) key2Pressed = false;

    static bool key3Pressed = false;
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && !key3Pressed) {
        spotLightOn = !spotLightOn;
        cout << "Spot Light: " << (spotLightOn ? "ON" : "OFF") << endl;
        key3Pressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_RELEASE) key3Pressed = false;

    static bool key5Pressed = false;
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS && !key5Pressed) {
        ambientOn = !ambientOn;
        cout << "Ambient: " << (ambientOn ? "ON" : "OFF") << endl;
        key5Pressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_RELEASE) key5Pressed = false;

    static bool key6Pressed = false;
    if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS && !key6Pressed) {
        diffuseOn = !diffuseOn;
        cout << "Diffuse: " << (diffuseOn ? "ON" : "OFF") << endl;
        key6Pressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_6) == GLFW_RELEASE) key6Pressed = false;

    static bool key7Pressed = false;
    if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS && !key7Pressed) {
        specularOn = !specularOn;
        cout << "Specular: " << (specularOn ? "ON" : "OFF") << endl;
        key7Pressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_7) == GLFW_RELEASE) key7Pressed = false;

    // Bird's eye (B)
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS) {
        camera.Position = glm::vec3(0.0f, 10.0f, 0.0f);
        camera.Yaw = -90.0f;
        camera.Pitch = -90.0f;
        camera.Roll = 0.0f;
        camera.updateCameraVectors();
    }

    // Orbit (F)
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) {
        float radius = 10.0f;
        orbitAngle += 50.0f * deltaTime;
        camera.Position = glm::vec3(
            sinf(glm::radians(orbitAngle)) * radius,
            5.0f,
            cosf(glm::radians(orbitAngle)) * radius);
        camera.updateCameraVectors();
    }
}