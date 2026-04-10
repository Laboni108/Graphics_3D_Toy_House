// =============================================================================
//  Scrolling Scenery Demo  –  OpenGL 3.3 Core
//  See startup console for full control list (3D toy house style + scene extras).
// =============================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#ifdef APIENTRY
#undef APIENTRY
#endif
#include <Windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")


#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"


// ?? Constants ?????????????????????????????????????????????????????????????????
const int   SCR_W = 1280, SCR_H = 720;
const float PI = 3.14159265f;

// ?? Camera ????????????????????????????????????????????????????????????????????
struct Camera
{
    glm::vec3 pos{ 0.f, 1.7f, 8.f };
    glm::vec3 front{ 0.f,-0.04f,-1.f };
    glm::vec3 worldUp{ 0,1,0 };
    float yaw = -90.f, pitch = -2.f, roll = 0.f;
    float fov = 65.f;
    float lastX = SCR_W / 2.f, lastY = SCR_H / 2.f;
    bool  firstMouse = true;
    float speed = 5.5f, sensitivity = 0.10f;
    void updateDir()
    {
        float r = glm::radians(yaw), p = glm::radians(pitch);
        front = glm::normalize(glm::vec3(cosf(r) * cosf(p), sinf(p), sinf(r) * cosf(p)));
    }
    glm::vec3 right() { return glm::normalize(glm::cross(front, worldUp)); }
    glm::mat4 view()
    {
        glm::vec3 r = glm::normalize(glm::cross(front, worldUp));
        if (glm::length(r) < 1e-4f) r = glm::vec3(1.f, 0.f, 0.f);
        glm::vec3 u = glm::normalize(glm::cross(r, front));
        float rad = glm::radians(roll), c = cosf(rad), s = sinf(rad);
        glm::vec3 upR = glm::normalize(u * c - r * s);
        return glm::lookAt(pos, pos + front, upR);
    }
} cam;

// ?? Collision ?????????????????????????????????????????????????????????????????
struct Cylinder {
    glm::vec3 pos;
    float radius;
};
static std::vector<Cylinder> g_obstacles;
static void addObs(glm::vec3 p, float r) { g_obstacles.push_back({ p, r }); }
static bool checkObs(glm::vec3 p) {
    // Keep the path and doorway corridor traversable so player can enter house.
    if (p.z < 8.0f && p.z > -22.0f && fabsf(p.x) < 1.8f) return false;

    const float CAM_R = 0.4f; // Camera "body" radius
    for (auto& ob : g_obstacles) {
        float dx = p.x - ob.pos.x, dz = p.z - ob.pos.z;
        if (sqrtf(dx * dx + dz * dz) < (ob.radius + CAM_R)) return true;
    }
    return false;
}

// ?? Globals ???????????????????????????????????????????????????????????????????

static GLuint g_prog;
static GLuint texGrass;
static GLuint texMushroom;
static GLuint texFern;
static GLuint texLeaf;
static GLuint texLeaf2;
static GLuint texTreeBark;
static bool   g_captured = false;
static bool   g_day = false;
static bool   g_rain = false;
static float  g_fogDensity = 0.0f; // Fog disabled
static float  g_thunderTimer = 0.0f; // Thunder flash duration

// Camera modes & lighting toggles (see console help)
static bool   g_orbitHouse = false;
static float  g_orbitAngle = 0.f;
static float  g_orbitRadius = 12.f;
static const glm::vec3 g_orbitTarget{ 0.f, 2.f, 0.f };
static bool   g_birdView = false;
static glm::vec3 g_birdSavedPos{ 0.f };
static float g_birdSavedYaw = -90.f, g_birdSavedPitch = -2.f, g_birdSavedRoll = 0.f;

static bool g_lightDir = true, g_lightPoint = true, g_lightSpot = true;
static bool g_lightAmb = true, g_lightDiff = true, g_lightSpec = true;

// Interaction & Animation State
static bool  g_barnDoorOpen = false;
static float g_barnDoorFactor = 0.f; // 0=closed, 1=open
static bool  g_ceilingFanOn = false;
static float g_fanBladeAngle = 0.f;
static float g_shutterSwing = 0.f; // 0=open, 1=closed (animated)
static bool  g_shutterTargetClosed = false;
static int   g_mushBobMode = 1; // 0=calm, 1=normal, 2=bouncy

// ?? Scene offsets – controls the S-curve layout ???????????????????????????????
static const glm::vec3 OFF_FOREST = { 0.f, 0.f, -15.f };  // ????? ???????
static const glm::vec3 OFF_CAMP = { -38.f, 0.f, +10.f };  // ??? ???? - ?????? ???? ????
static const glm::vec3 OFF_VILLAGE = { -50.f, 0.f, -40.f };  // ??? ????
static const glm::vec3 OFF_BARN = { -45.f, 0.f, +60.f };  // ?????? ??????? ????, ????????? ??
static const glm::vec3 OFF_TOWER = { +45.f, 0.f, +45.f };  // ????? ??????
static const glm::vec3 OFF_MED = { 0.f, 0.f, +40.f };     // ???? ?????? -30.f, 0.f, -40.f
static const glm::vec3 OFF_CASTLE = { +35.f, 0.f, +30.f }; // ????? ??????? ?????

static bool g_barnLanternsOn = true;

// Fire position derived from campsite offset (campsite is 8 units left of road)
static const glm::vec3 FIRE_BASE{ -10.8f, 0.f, -37.f };
#define FIRE_P (FIRE_BASE + OFF_CAMP)

// Lamp world positions (medieval town stays at centre, off=0)
static const glm::vec3 LAMP_WORLD[] =
{
    // Medieval town (5 lamps)
    {-4.f + OFF_MED.x, 5.15f, -198.f + OFF_MED.z},
    { 4.f + OFF_MED.x, 5.15f, -198.f + OFF_MED.z},
    {-4.f + OFF_MED.x, 5.15f, -186.f + OFF_MED.z},
    { 4.f + OFF_MED.x, 5.15f, -186.f + OFF_MED.z},
    { 0.f + OFF_MED.x, 5.15f, -174.f + OFF_MED.z},

    // Castle gate lamps (Properly calculated to match drawSceneCastle locations)
    // Castle is at: z = -77.f + OFF_CASTLE.z, x = OFF_CASTLE.x
    // Lamps are at: off.x - 10.5f and off.x - 5.5f, z = z_base + 8.f
    { OFF_CASTLE.x - 10.5f, 5.15f, -77.f + OFF_CASTLE.z + 8.f },
    { OFF_CASTLE.x - 5.5f, 5.15f, -77.f + OFF_CASTLE.z + 8.f },

    // Barn interior lamps
    // Barn is at: z = -113.f + OFF_BARN.z, x = OFF_BARN.x
    // Drawn via drawLampPost inside drawBarn at p = {OFF_BARN.x, 0, -113.f + OFF_BARN.z}
    // offsets inside barn: z= -2.0 and z=+2.5
    { OFF_BARN.x, 5.15f, -113.f + OFF_BARN.z - 2.0f },
    { OFF_BARN.x, 5.15f, -113.f + OFF_BARN.z + 2.5f }
};
static const int NUM_LAMPS = 9;

// Forward declarations for scene helpers to prevent build order errors
static void drawBarrel(glm::vec3 p);
static void drawLampPost(glm::vec3 p);
static void drawCastle(glm::vec3 pos);

static void drawTree(glm::vec3 p, float sc, int seed = 0);
static void drawMushroom(glm::vec3 p, float sc, glm::vec3 cap);
static void drawFractalSnowflake(glm::vec3 p, float size, int depth);

// ?? Mesh type ?????????????????????????????????????????????????????????????????
using Mesh = std::vector<float>;

static void pv(Mesh& m, float x, float y, float z,
    float nx, float ny, float nz,
    float s = 0.f, float t = 0.f)
{
    m.push_back(x); m.push_back(y); m.push_back(z);
    m.push_back(nx); m.push_back(ny); m.push_back(nz);
    m.push_back(s); m.push_back(t);
}

static void quad(Mesh& m, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n)
{
    pv(m, a.x, a.y, a.z, n.x, n.y, n.z); pv(m, b.x, b.y, b.z, n.x, n.y, n.z);
    pv(m, c.x, c.y, c.z, n.x, n.y, n.z); pv(m, a.x, a.y, a.z, n.x, n.y, n.z);
    pv(m, c.x, c.y, c.z, n.x, n.y, n.z); pv(m, d.x, d.y, d.z, n.x, n.y, n.z);
}

// ?? Primitive builders ????????????????????????????????????????????????????????
static Mesh mkBox()
{
    Mesh m;
    // ??????? face ? UV coordinate ??? ??? ???
    // ?????? face
    pv(m, -1, -1, 1, 0, 0, 1, 0, 0); pv(m, 1, -1, 1, 0, 0, 1, 1, 0);
    pv(m, 1, 1, 1, 0, 0, 1, 1, 1); pv(m, -1, -1, 1, 0, 0, 1, 0, 0);
    pv(m, 1, 1, 1, 0, 0, 1, 1, 1); pv(m, -1, 1, 1, 0, 0, 1, 0, 1);
    // ?????? face
    pv(m, 1, -1, -1, 0, 0, -1, 0, 0); pv(m, -1, -1, -1, 0, 0, -1, 1, 0);
    pv(m, -1, 1, -1, 0, 0, -1, 1, 1); pv(m, 1, -1, -1, 0, 0, -1, 0, 0);
    pv(m, -1, 1, -1, 0, 0, -1, 1, 1); pv(m, 1, 1, -1, 0, 0, -1, 0, 1);
    // ???? face ???? ???????...
    // (???, ???, ???, ??? — ????????? UV 0-1 ??????)
    pv(m, -1, -1, -1, -1, 0, 0, 0, 0); pv(m, -1, -1, 1, -1, 0, 0, 1, 0);
    pv(m, -1, 1, 1, -1, 0, 0, 1, 1); pv(m, -1, -1, -1, -1, 0, 0, 0, 0);
    pv(m, -1, 1, 1, -1, 0, 0, 1, 1); pv(m, -1, 1, -1, -1, 0, 0, 0, 1);
    pv(m, 1, -1, 1, 1, 0, 0, 0, 0); pv(m, 1, -1, -1, 1, 0, 0, 1, 0);
    pv(m, 1, 1, -1, 1, 0, 0, 1, 1); pv(m, 1, -1, 1, 1, 0, 0, 0, 0);
    pv(m, 1, 1, -1, 1, 0, 0, 1, 1); pv(m, 1, 1, 1, 1, 0, 0, 0, 1);
    pv(m, -1, 1, 1, 0, 1, 0, 0, 0); pv(m, 1, 1, 1, 0, 1, 0, 1, 0);
    pv(m, 1, 1, -1, 0, 1, 0, 1, 1); pv(m, -1, 1, 1, 0, 1, 0, 0, 0);
    pv(m, 1, 1, -1, 0, 1, 0, 1, 1); pv(m, -1, 1, -1, 0, 1, 0, 0, 1);
    pv(m, -1, -1, -1, 0, -1, 0, 0, 0); pv(m, 1, -1, -1, 0, -1, 0, 1, 0);
    pv(m, 1, -1, 1, 0, -1, 0, 1, 1); pv(m, -1, -1, -1, 0, -1, 0, 0, 0);
    pv(m, 1, -1, 1, 0, -1, 0, 1, 1); pv(m, -1, -1, 1, 0, -1, 0, 0, 1);
    return m;
}
static Mesh mkCyl(int segs = 60)
{
    Mesh m; float st = 2 * PI / segs;
    for (int i = 0; i < segs; i++) {
        float a0 = i * st, a1 = (i + 1) * st;
        float u0 = (float)i / segs, u1 = (float)(i + 1) / segs;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        pv(m, c0, -1, s0, c0, 0, s0, u0, 0.f); pv(m, c1, -1, s1, c1, 0, s1, u1, 0.f); pv(m, c1, 1, s1, c1, 0, s1, u1, 1.f);
        pv(m, c0, -1, s0, c0, 0, s0, u0, 0.f); pv(m, c1, 1, s1, c1, 0, s1, u1, 1.f); pv(m, c0, 1, s0, c0, 0, s0, u0, 1.f);
        pv(m, 0, 1, 0, 0, 1, 0, 0.5f, 0.5f); pv(m, c0, 1, s0, 0, 1, 0, u0, 1.f); pv(m, c1, 1, s1, 0, 1, 0, u1, 1.f);
        pv(m, 0, -1, 0, 0, -1, 0, 0.5f, 0.5f); pv(m, c1, -1, s1, 0, -1, 0, u1, 1.f); pv(m, c0, -1, s0, 0, -1, 0, u0, 1.f);
    }
    return m;
}
static Mesh mkSph(int segs = 16)
{
    Mesh m; float ps = PI / segs, ts = 2 * PI / segs;
    for (int i = 0; i < segs; i++) {
        float p0 = i * ps - PI / 2.f, p1 = (i + 1) * ps - PI / 2.f;
        for (int j = 0; j < segs; j++) {
            float t0 = j * ts, t1 = (j + 1) * ts;
            auto P = [](float p, float t)->glm::vec3 {
                return{ cosf(p) * cosf(t), sinf(p), cosf(p) * sinf(t) };
                };
            glm::vec3 v00 = P(p0, t0), v10 = P(p1, t0), v01 = P(p0, t1), v11 = P(p1, t1);
            // UV: u = j/segs, v = i/segs
            float u0 = (float)j / segs, u1 = (float)(j + 1) / segs;
            float vv0 = (float)i / segs, vv1 = (float)(i + 1) / segs;
            pv(m, v00.x, v00.y, v00.z, v00.x, v00.y, v00.z, u0, vv0);
            pv(m, v10.x, v10.y, v10.z, v10.x, v10.y, v10.z, u0, vv1);
            pv(m, v11.x, v11.y, v11.z, v11.x, v11.y, v11.z, u1, vv1);
            pv(m, v00.x, v00.y, v00.z, v00.x, v00.y, v00.z, u0, vv0);
            pv(m, v11.x, v11.y, v11.z, v11.x, v11.y, v11.z, u1, vv1);
            pv(m, v01.x, v01.y, v01.z, v01.x, v01.y, v01.z, u1, vv0);
        }
    }
    return m;
}
static Mesh mkCone(int segs = 18)
{
    Mesh m; float st = 2 * PI / segs;
    for (int i = 0; i < segs; i++) {
        float a0 = i * st, a1 = (i + 1) * st;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        glm::vec3 n0 = glm::normalize(glm::vec3(c0, 0.45f, s0));
        glm::vec3 n1 = glm::normalize(glm::vec3(c1, 0.45f, s1));
        glm::vec3 nt = glm::normalize(glm::vec3((c0 + c1) * .5f, 0.45f, (s0 + s1) * .5f));
        pv(m, c0, 0, s0, n0.x, n0.y, n0.z); pv(m, c1, 0, s1, n1.x, n1.y, n1.z); pv(m, 0, 1, 0, nt.x, nt.y, nt.z);
        pv(m, 0, 0, 0, 0, -1, 0); pv(m, c1, 0, s1, 0, -1, 0); pv(m, c0, 0, s0, 0, -1, 0);
    }
    return m;
}
static Mesh mkRoof()
{
    Mesh m;
    glm::vec3 lN = glm::normalize(glm::vec3(-1, 1, 0)), rN = glm::normalize(glm::vec3(1, 1, 0));
    quad(m, { -1,0,-1 }, { 0,1,-1 }, { 0,1,1 }, { -1,0,1 }, lN);
    quad(m, { 0,1,-1 }, { 1,0,-1 }, { 1,0,1 }, { 0,1,1 }, rN);
    pv(m, -1, 0, -1, 0, 0, -1); pv(m, 1, 0, -1, 0, 0, -1); pv(m, 0, 1, -1, 0, 0, -1);
    pv(m, 1, 0, 1, 0, 0, 1);   pv(m, -1, 0, 1, 0, 0, 1);  pv(m, 0, 1, 1, 0, 0, 1);
    return m;
}
static Mesh mkStars(int n = 500)
{
    Mesh m; srand(101);
    for (int i = 0; i < n; i++) {
        float th = ((float)rand() / RAND_MAX) * 2 * PI;
        float ph = ((float)rand() / RAND_MAX) * PI - PI * 0.5f;
        float r = 60.f;
        pv(m, r * cosf(ph) * cosf(th), r * sinf(ph) + 2.f, r * cosf(ph) * sinf(th), 0, 1, 0);
    }
    return m;
}

static Mesh mkSkyDome(int segs = 32, float tileX = 4.0f)
{
    Mesh m; float ps = PI / segs, ts = 2 * PI / segs;
    for (int i = 0; i < segs; i++) {
        float p0 = i * ps - PI / 2.f, p1 = (i + 1) * ps - PI / 2.f;
        for (int j = 0; j < segs; j++) {
            float t0 = j * ts, t1 = (j + 1) * ts;
            auto P = [](float p, float t)->glm::vec3 {
                return{ cosf(p) * cosf(t), sinf(p), cosf(p) * sinf(t) };
                };
            glm::vec3 v00 = P(p0, t0), v10 = P(p1, t0), v01 = P(p0, t1), v11 = P(p1, t1);

            // Tiled UV mapped horizontally, standard linearly vertically
            float u0 = ((float)j / segs) * tileX;
            float u1 = ((float)(j + 1) / segs) * tileX;
            float raw_v0 = (float)i / segs;
            float raw_v1 = (float)(i + 1) / segs;
            // Map the texture from slightly below the equator (0.35) to the top (1.0)
            float vv0 = (raw_v0 - 0.35f) / 0.65f;
            float vv1 = (raw_v1 - 0.35f) / 0.65f;

            pv(m, v00.x, v00.y, v00.z, v00.x, v00.y, v00.z, u0, vv0);
            pv(m, v10.x, v10.y, v10.z, v10.x, v10.y, v10.z, u0, vv1);
            pv(m, v11.x, v11.y, v11.z, v11.x, v11.y, v11.z, u1, vv1);

            pv(m, v00.x, v00.y, v00.z, v00.x, v00.y, v00.z, u0, vv0);
            pv(m, v11.x, v11.y, v11.z, v11.x, v11.y, v11.z, u1, vv1);
            pv(m, v01.x, v01.y, v01.z, v01.x, v01.y, v01.z, u1, vv0);
        }
    }
    return m;
}

// ?? VAO builder ???????????????????????????????????????????????????????????????
static GLuint mkVAO(const Mesh& mesh, int& cnt)
{
    cnt = (int)mesh.size() / 8;   // ? 6 ???? 8 ???
    GLuint va, vb;
    glGenVertexArrays(1, &va); glGenBuffers(1, &vb);
    glBindVertexArray(va);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBufferData(GL_ARRAY_BUFFER, mesh.size() * sizeof(float), mesh.data(), GL_STATIC_DRAW);

    // attr 0: position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // attr 1: normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // attr 2: texCoord  ? ????
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return va;
}

// ?? Shader loader ?????????????????????????????????????????????????????????????
static std::string readFile(const char* path)
{
    std::ifstream f(path);
    if (!f) { std::cerr << "Cannot open: " << path << "\n"; return ""; }
    std::stringstream ss; ss << f.rdbuf(); return ss.str();
}
static GLuint mkProg(const char* vp, const char* fp)
{
    auto vs_str = readFile(vp); auto fs_str = readFile(fp);
    const char* vc = vs_str.c_str(); const char* fc = fs_str.c_str();
    int ok; char log[1024];
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vc, nullptr); glCompileShader(vs);
    glGetShaderiv(vs, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(vs, 1024, nullptr, log); std::cerr << "VS:\n" << log << "\n"; }
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fc, nullptr); glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(fs, 1024, nullptr, log); std::cerr << "FS:\n" << log << "\n"; }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) { glGetProgramInfoLog(prog, 1024, nullptr, log); std::cerr << "LINK:\n" << log << "\n"; }
    glDeleteShader(vs); glDeleteShader(fs);
    return prog;
}

// ?? Uniform helpers ???????????????????????????????????????????????????????????
static void u(const char* n, const glm::mat4& v) { glUniformMatrix4fv(glGetUniformLocation(g_prog, n), 1, GL_FALSE, glm::value_ptr(v)); }
static void u(const char* n, const glm::vec3& v) { glUniform3fv(glGetUniformLocation(g_prog, n), 1, glm::value_ptr(v)); }
static void u(const char* n, float v) { glUniform1f(glGetUniformLocation(g_prog, n), v); }
static void u(const char* n, int v) { glUniform1i(glGetUniformLocation(g_prog, n), v); }
static void uv3a(const char* nm, int idx, const glm::vec3& v)
{
    char buf[64]; snprintf(buf, 64, "%s[%d]", nm, idx);
    glUniform3fv(glGetUniformLocation(g_prog, buf), 1, glm::value_ptr(v));
}

// ?? Mesh VAOs ?????????????????????????????????????????????????????????????????
static GLuint bxV, cyV, spV, cnV, rfV, stV, sdV;
static int    bxC, cyC, spC, cnC, rfC, stC, sdC;

// ?? Globals for Textures ??????????????????????????????????????????????????????
static GLuint texWall, texWindows, texRoof, texWood, texStone, texPlanks, texWindowArch;
static GLuint texPath;   // dedicated path/road texture
static GLuint texHouse;  // Disney house wall colour texture (cream/lavender)
static GLuint texCastle;
static GLuint texFrog;
static GLuint texBarnWall, texBarnInner, texBarnFloor, texBarnRoof, texBarnDoor;
static GLuint texHorizon;
static GLuint texFace, texTorso, texArms, texHands, texLegs, texBoots, texLowerPart;

static GLuint loadTexture(const char* path) {
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    int w, h, nc;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &nc, 0);
    if (data) {
        GLenum f = (nc == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, f, w, h, 0, f, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else {
        std::cerr << "Failed to load: " << path << "\n";
        glDeleteTextures(1, &texID);
        texID = 0;
    }
    stbi_image_free(data);
    return texID;
}

static void drwTex(GLuint va, int cnt, const glm::mat4& m, GLuint texID, int matType = 7, bool emissive = false, GLenum mode = GL_TRIANGLES)
{
    u("model", m);
    u("objectColor", glm::vec3(1.0f));
    u("matType", matType); u("isEmissive", (int)emissive);
    if (texID > 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texID);
        u("tex0", 0);
    }
    glBindVertexArray(va);
    glDrawArrays(mode, 0, cnt);
}

// ?? Core draw call ????????????????????????????????????????????????????????????
static void drw(GLuint va, int cnt, const glm::mat4& m, glm::vec3 col,
    int matType = 0, bool emissive = false, GLenum mode = GL_TRIANGLES)
{
    u("model", m); u("objectColor", col);
    u("matType", matType); u("isEmissive", (int)emissive);
    glBindVertexArray(va);
    glDrawArrays(mode, 0, cnt);
}

// ?? Bezier & Fractal Logic ??????????????????????????????????????????????????
static void drawBezierArch(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, float thickness) {
    const int segments = 20;
    for (int i = 0; i < segments; i++) {
        float t = (float)i / segments;
        float nt = (float)(i + 1) / segments;
        auto bezier = [&](float bt) {
            return powf(1 - bt, 3) * p0 + 3.f * powf(1 - bt, 2) * bt * p1 + 3.f * (1 - bt) * bt * bt * p2 + bt * bt * bt * p3;
            };
        glm::vec3 a = bezier(t);
        glm::vec3 b = bezier(nt);
        glm::vec3 mid = (a + b) * 0.5f;
        float len = glm::length(b - a);
        glm::mat4 m = glm::translate(glm::mat4(1), mid);
        glm::vec3 dir = glm::normalize(b - a);
        glm::vec3 up = { 0, 1, 0 };
        glm::vec3 axis = glm::cross(up, dir);
        if (glm::length(axis) > 0.001f) {
            float angle = acosf(glm::dot(up, dir));
            m = glm::rotate(m, angle, axis);
        }
        m = glm::scale(m, { thickness, len * 0.5f, thickness });
        drw(cyV, cyC, m, { 0.4f, 0.35f, 0.3f });
    }
}

static void drawHangingBanner(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 col) {
    const int segments = 12;
    for (int i = 0; i < segments; i++) {
        float t = (float)i / segments;
        float nt = (float)(i + 1) / segments;
        auto bezier = [&](float bt) {
            return powf(1 - bt, 2) * p0 + 2.f * (1 - bt) * bt * p1 + bt * bt * p2;
            };
        glm::vec3 a = bezier(t);
        glm::vec3 b = bezier(nt);
        glm::vec3 mid = (a + b) * 0.5f;
        float len = glm::length(b - a);
        glm::mat4 m = glm::translate(glm::mat4(1), mid);
        glm::vec3 dir = glm::normalize(b - a);
        glm::vec3 up = { 0, 1, 0 };
        glm::vec3 axis = glm::cross(up, dir);
        if (glm::length(axis) > 0.001f) {
            float angle = acosf(glm::dot(up, dir));
            m = glm::rotate(m, angle, axis);
        }
        m = glm::scale(m, { 0.45f, len * 0.52f, 0.03f });
        drw(bxV, bxC, m, col);
    }
}
static void drawBarrel(glm::vec3 p);

static void drawMarketStall(glm::vec3 p, float yaw, glm::vec3 color) {
    glm::mat4 base = glm::translate(glm::mat4(1), p);
    base = glm::rotate(base, yaw, { 0, 1, 0 });
    for (float x : {-1.2f, 1.2f}) for (float z : {-1.2f, 1.2f}) {
        glm::mat4 m = glm::translate(base, { x, 1.2f, z });
        m = glm::scale(m, { 0.08f, 1.2f, 0.08f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
    glm::mat4 table = glm::translate(base, { 0, 0.8f, 0 });
    table = glm::scale(table, { 1.3f, 0.05f, 1.3f });
    drwTex(bxV, bxC, table, texWood, 8);

    // Props on the table
    drawBarrel(p + glm::vec3(0.5f, 0, 0.4f));
    glm::mat4 crate = glm::translate(base, { -0.5f, 0.95f, -0.3f });
    crate = glm::scale(crate, { 0.3f, 0.25f, 0.3f });
    drwTex(bxV, bxC, crate, texPlanks, 8);

    glm::vec3 c0 = { -1.4f, 2.4f, -1.4f }, c1 = { 0.0f, 2.0f, -1.4f }, c2 = { 1.4f, 2.4f, -1.4f };
    float tNow = (float)glfwGetTime();
    float sway = sinf(tNow * 1.5f) * 0.08f;
    for (float z = -1.4f; z <= 1.4f; z += 0.55f) {
        glm::vec3 w0 = glm::vec3(base * glm::vec4(c0 + glm::vec3(0, sway, z + 1.4f), 1.0f));
        glm::vec3 w1 = glm::vec3(base * glm::vec4(c1 + glm::vec3(0, sway * 0.5f, z + 1.4f), 1.0f));
        glm::vec3 w2 = glm::vec3(base * glm::vec4(c2 + glm::vec3(0, sway, z + 1.4f), 1.0f));
        drawHangingBanner(w0, w1, w2, color);
    }
}

static void drawFractalIvy(glm::vec3 p, glm::vec3 normal, float len, int depth) {
    if (depth <= 0) return;
    glm::vec3 up = abs(normal.y) > 0.9f ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
    glm::vec3 tangent = glm::normalize(glm::cross(normal, up));
    glm::vec3 bitangent = glm::cross(normal, tangent);
    for (int i = 0; i < 2; i++) {
        float ang = (float)i * 3.1f + (float)depth * 0.4f + sinf((float)glfwGetTime() * 0.5f) * 0.1f;
        glm::vec3 dir = glm::normalize(tangent * cosf(ang) + bitangent * sinf(ang) + normal * 0.1f);
        glm::vec3 end = p + dir * len;
        glm::mat4 m = glm::translate(glm::mat4(1), (p + end) * 0.5f);
        m = glm::scale(m, { 0.04f, len * 0.5f, 0.03f });
        drw(cyV, cyC, m, { 0.1f, 0.35f, 0.05f });

        // Blooms (Small colorful spheres on the ivy)
        if (depth < 3) {
            glm::mat4 lm = glm::translate(glm::mat4(1), end);
            lm = glm::scale(lm, glm::vec3(0.065f));
            glm::vec3 bloomCol = (depth % 2 == 0) ? glm::vec3(0.9f, 0.2f, 0.4f) : glm::vec3(0.2f, 0.4f, 0.9f);
            drw(spV, spC, lm, bloomCol);
        }
        drawFractalIvy(end, normal, len * 0.72f, depth - 1);
    }
}

static void drawFractalSnowflake(glm::vec3 p, float size, int depth) {
    if (depth <= 0) return;
    glm::mat4 m = glm::translate(glm::mat4(1), p);
    m = glm::scale(m, { size, 0.01f, size * 0.1f });
    for (int i = 0; i < 3; i++) {
        glm::mat4 r = glm::rotate(m, (float)i * PI / 3.f, { 0, 1, 0 });
        drw(bxV, bxC, r, { 0.8f, 0.9f, 1.0f });
    }
    if (depth > 1) {
        for (int i = 0; i < 6; i++) {
            float ang = i * PI / 3.f;
            drawFractalSnowflake(p + glm::vec3(cosf(ang), 0, sinf(ang)) * size * 0.8f, size * 0.4f, depth - 1);
        }
    }
}

static void drawFractalTree(glm::vec3 p, glm::vec3 dir, float len, float thick, int depth) {
    if (depth <= 0) return;
    glm::vec3 end = p + dir * len;
    glm::mat4 m = glm::translate(glm::mat4(1), (p + end) * 0.5f);
    glm::vec3 up = { 0, 1, 0 };
    glm::vec3 axis = glm::cross(up, dir);
    if (glm::length(axis) > 0.001f) {
        float angle = acosf(glm::dot(up, dir));
        m = glm::rotate(m, angle, axis);
    }
    m = glm::scale(m, { thick, len * 0.5f, thick });
    drwTex(cyV, cyC, m, texWood, 7);

    if (depth > 1) {
        float ang = 0.5f;
        glm::vec3 d1 = glm::normalize(dir + glm::vec3(sinf(ang), cosf(ang), 0) * 0.5f);
        glm::vec3 d2 = glm::normalize(dir + glm::vec3(-sinf(ang), cosf(ang), 0) * 0.5f);
        drawFractalTree(end, d1, len * 0.7f, thick * 0.6f, depth - 1);
        drawFractalTree(end, d2, len * 0.7f, thick * 0.6f, depth - 1);
    }
}

// =============================================================================
// ?? Object builders (unchanged) ???????????????????????????????????????????????
// =============================================================================


// === Natural Bezier Curved Trunk & Fractal Canopy ===
static void drawCurlyCanopy(glm::vec3 start, glm::vec3 dir, float length, float thickness, int depth, glm::vec3 leafCol) {
    if (depth <= 0) return;

    glm::vec3 end = start + dir * length;
    glm::vec3 center = (start + end) * 0.5f;
    glm::mat4 m = glm::translate(glm::mat4(1), center);

    glm::vec3 up = glm::vec3(0, 1, 0);
    glm::vec3 axis = glm::cross(up, dir);
    if (glm::length(axis) > 0.001f) {
        float angle = acosf(glm::clamp(glm::dot(up, glm::normalize(dir)), -1.0f, 1.0f));
        m = glm::rotate(m, angle, glm::normalize(axis));
    }

    // Only render dense leaves at the very tips to massively improve FPS
    if (depth <= 1) {
        // Flattened spheres (ovals) colored purely green
        glm::mat4 lm1 = glm::scale(m, { thickness * 8.0f, length * 1.5f, thickness * 0.5f });
        drw(spV, spC, lm1, leafCol);

        glm::mat4 lm2 = glm::rotate(lm1, glm::radians(90.0f), glm::vec3(0, 1, 0));
        drw(spV, spC, lm2, leafCol);

        glm::mat4 lm3 = glm::rotate(lm1, glm::radians(45.0f), glm::vec3(1, 0, 0));
        drw(spV, spC, lm3, leafCol);
    }
    else {
        glm::mat4 tm = glm::scale(m, { thickness, length * 0.5f, thickness });
        drwTex(cyV, cyC, tm, texWood, 7);
    }

    // Increase density to 4 branches per explicit request
    int subBranches = 4;
    float spreadAngle = 0.55f + (depth * 0.15f);
    float yawInc = glm::radians(360.0f / subBranches);

    for (int i = 0; i < subBranches; i++) {
        glm::vec3 orth1 = glm::length(axis) > 0.001f ? glm::normalize(axis) : glm::vec3(1, 0, 0);
        glm::vec3 orth2 = glm::normalize(glm::cross(dir, orth1));

        float yaw = i * yawInc;
        glm::vec3 pitchDir = glm::normalize(dir * cosf(spreadAngle) + orth1 * sinf(spreadAngle));
        glm::mat4 rot = glm::rotate(glm::mat4(1), yaw, dir);
        glm::vec3 branchDir = glm::normalize(glm::vec3(rot * glm::vec4(pitchDir, 0.0f)));

        glm::vec3 curlBack = glm::vec3(0, 1, 0);
        branchDir = glm::normalize(branchDir * 0.65f + curlBack * 0.35f);

        drawCurlyCanopy(end, branchDir, length * 0.70f, thickness * 0.6f, depth - 1, leafCol);
    }
}

static void drawTree(glm::vec3 p, float sc, int seed)
{
    srand(seed);
    float trunkH = sc * (2.6f + (seed % 4) * 0.2f);
    float baseR = sc * (0.18f + (seed % 3) * 0.015f);
    GLuint barkTex = (texTreeBark > 0) ? texTreeBark : texWood;
    GLuint leafTexA = (seed % 2 == 0) ? texLeaf : texLeaf2;
    GLuint leafTexB = (seed % 2 == 0) ? texLeaf2 : texLeaf;
    if (leafTexA == 0) leafTexA = texLeaf2;
    if (leafTexB == 0) leafTexB = texLeaf;

    // Trunk
    for (int seg = 0; seg < 3; seg++) {
        float y0 = seg * trunkH / 3.0f;
        float y1 = (seg + 1) * trunkH / 3.0f;
        float mid = (y0 + y1) * 0.5f;
        float taper = 1.0f - seg * 0.20f;
        glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, mid, 0));
        m = glm::scale(m, { baseR * taper, (trunkH / 3.0f) * 0.52f, baseR * taper });
        drwTex(cyV, cyC, m, barkTex, 7);
    }

    struct Br { glm::vec3 s, d; float len, t; int depth; };
    std::vector<Br> stk;
    glm::vec3 top = p + glm::vec3(0, trunkH, 0);
    for (int i = 0; i < 3; i++) {
        float yaw = (float)i * (2.0f * PI / 3.0f) + seed * 0.37f;
        glm::vec3 dir = glm::normalize(glm::vec3(cosf(yaw) * 0.45f, 0.80f, sinf(yaw) * 0.45f));
        stk.push_back({ top, dir, sc * 1.05f, baseR * 0.55f, 5 });
    }

    while (!stk.empty()) {
        Br b = stk.back();
        stk.pop_back();
        if (b.depth <= 0 || b.len < 0.06f) continue;

        glm::vec3 e = b.s + b.d * b.len;
        glm::vec3 mid = (b.s + e) * 0.5f;
        float segLen = glm::length(e - b.s);

        if (b.t > 0.014f) {
            glm::mat4 m = glm::translate(glm::mat4(1), mid);
            glm::vec3 up = { 0, 1, 0 };
            glm::vec3 ax = glm::cross(up, b.d);
            if (glm::length(ax) > 0.001f) {
                float ang = acosf(glm::clamp(glm::dot(up, glm::normalize(b.d)), -1.0f, 1.0f));
                m = glm::rotate(m, ang, glm::normalize(ax));
            }
            m = glm::scale(m, { b.t, segLen * 0.52f, b.t });
            drwTex(cyV, cyC, m, barkTex, 7);
        }

        // Textured leaf clusters at branch tips
        if (b.depth <= 2) {
            float lsz = sc * (0.22f + b.depth * 0.09f);
            glm::mat4 lm = glm::translate(glm::mat4(1), e);
            lm = glm::scale(lm, { lsz * 1.35f, lsz * 0.95f, lsz * 1.35f });
            drwTex(spV, spC, lm, leafTexA, 7);

            glm::mat4 lm2 = glm::translate(glm::mat4(1), e + glm::vec3(lsz * 0.35f, 0, -lsz * 0.25f));
            lm2 = glm::scale(lm2, { lsz * 0.90f, lsz * 0.70f, lsz * 0.90f });
            drwTex(spV, spC, lm2, leafTexB, 7);
        }

        float spread = 0.40f + (5 - b.depth) * 0.07f;
        glm::vec3 up = { 0, 1, 0 };
        glm::vec3 ax = glm::cross(up, b.d);
        glm::vec3 orth = glm::length(ax) > 0.001f ? glm::normalize(ax) : glm::vec3(1, 0, 0);

        for (int i = 0; i < 2; i++) {
            float yaw = (float)i * PI + (seed + b.depth) * 0.61f;
            glm::vec3 pitchDir = glm::normalize(b.d * cosf(spread) + orth * sinf(spread));
            glm::mat4 rot = glm::rotate(glm::mat4(1), yaw, b.d);
            glm::vec3 child = glm::normalize(glm::vec3(rot * glm::vec4(pitchDir, 0.0f)));
            child = glm::normalize(child * 0.72f + glm::vec3(0, 1, 0) * 0.28f);
            stk.push_back({ e, child, b.len * 0.66f, b.t * 0.58f, b.depth - 1 });
        }
    }

    glm::mat4 ao = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.01f, 0));
    ao = glm::scale(ao, { sc * 1.6f, 0.01f, sc * 1.6f });
    drw(cyV, cyC, ao, { 0.05f, 0.05f, 0.05f });
}
static float mushBobAmp()
{
    static const float a[] = { 0.03f, 0.09f, 0.18f };
    return a[g_mushBobMode % 3];
}
static float mushBobFreq()
{
    static const float f[] = { 0.9f, 1.6f, 2.5f };
    return f[g_mushBobMode % 3];
}
static void drawMushroom(glm::vec3 p, float sc, glm::vec3 cap)
{
    float t = (float)glfwGetTime();
    float bob = sinf(t * mushBobFreq() + p.x * 0.4f + p.z * 0.37f) * mushBobAmp() * sc;
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, sc * 0.42f + bob, 0));
    m = glm::scale(m, { sc * 0.11f,sc * 0.42f,sc * 0.11f });
    drw(cyV, cyC, m, { 0.76f,0.72f,0.66f }); // Stem color improved slightly

    // Top cap with texture
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, sc * 0.88f + bob, 0));
    m = glm::scale(m, { sc * 0.42f, sc * 0.24f, sc * 0.42f });
    drwTex(spV, spC, m, texMushroom, 7);
}
static void drawHuman(glm::vec3 p, float t, float yaw = 0.f, GLuint fTex = 0, GLuint tTex = 0, GLuint lpTex = 0, GLuint aTex = 0, GLuint hTex = 0, GLuint lTex = 0, GLuint bTex = 0)
{
    // Natural walking cadence
    float walkSpeed = 4.2f;
    float bob = fabsf(sinf(t * walkSpeed)) * 0.06f;

    glm::mat4 base = glm::translate(glm::mat4(1), p + glm::vec3(0, bob, 0));
    base = glm::rotate(base, yaw, { 0, 1, 0 });

    // Subtle torso sway
    float tilt = sinf(t * walkSpeed) * 0.025f;
    base = glm::rotate(base, tilt, { 0, 0, 1 });

    // 1. Head (rounder, with neck)
    // Neck
    glm::mat4 mNeck = glm::translate(base, { 0, 2.02f, 0 });
    mNeck = glm::scale(mNeck, { 0.07f, 0.08f, 0.07f });
    drw(cyV, cyC, mNeck, { 0.88f, 0.68f, 0.52f }, 1);
    // Head
    glm::mat4 mFace = glm::translate(base, { 0, 2.22f, 0 });
    mFace = glm::scale(mFace, { 0.22f, 0.26f, 0.22f });
    if (fTex > 0) drwTex(spV, spC, mFace, fTex, 1);
    else drw(spV, spC, mFace, { 0.90f, 0.70f, 0.53f }, 1);

    // 2. Upper Torso (shoulders)
    glm::mat4 mShould = glm::translate(base, { 0, 1.82f, 0 });
    mShould = glm::scale(mShould, { 0.38f, 0.12f, 0.20f });
    if (tTex > 0) drwTex(bxV, bxC, mShould, tTex, 1);
    else drw(bxV, bxC, mShould, { 0.18f, 0.28f, 0.48f }, 1);
    // Chest/Torso
    glm::mat4 mTorso = glm::translate(base, { 0, 1.50f, 0 });
    mTorso = glm::scale(mTorso, { 0.32f, 0.28f, 0.18f });
    if (tTex > 0) drwTex(bxV, bxC, mTorso, tTex, 1);
    else drw(bxV, bxC, mTorso, { 0.18f, 0.28f, 0.48f }, 1);

    // 3. Waist/Belt
    glm::mat4 mLP = glm::translate(base, { 0, 1.18f, 0 });
    mLP = glm::scale(mLP, { 0.30f, 0.08f, 0.18f });
    if (lpTex > 0) drwTex(bxV, bxC, mLP, lpTex, 1);
    else drw(bxV, bxC, mLP, { 0.28f, 0.18f, 0.10f }, 1);

    // 4. Arms — upper + forearm with elbow bend
    for (float ax : {-0.42f, 0.42f}) {
        float swing = sinf(t * walkSpeed + (ax > 0 ? 0.f : PI)) * 0.40f;
        glm::mat4 mArm = glm::translate(base, { ax, 1.75f, 0.f });
        mArm = glm::rotate(mArm, swing, { 1, 0, 0 });

        // Upper arm (cylinder for roundness)
        glm::mat4 mUpper = glm::translate(mArm, { 0.f, -0.18f, 0.f });
        glm::mat4 mUpperS = glm::scale(mUpper, { 0.065f, 0.18f, 0.065f });
        if (aTex > 0) drwTex(cyV, cyC, mUpperS, aTex, 1);
        else drw(cyV, cyC, mUpperS, { 0.88f, 0.68f, 0.52f }, 1);

        // Forearm (slightly bent)
        glm::mat4 mFore = glm::translate(mUpper, { 0.f, -0.22f, 0.03f });
        mFore = glm::rotate(mFore, 0.25f, { 1, 0, 0 });
        glm::mat4 mForeS = glm::scale(mFore, { 0.055f, 0.16f, 0.055f });
        if (aTex > 0) drwTex(cyV, cyC, mForeS, aTex, 1);
        else drw(cyV, cyC, mForeS, { 0.88f, 0.68f, 0.52f }, 1);

        // Hand (small sphere)
        glm::mat4 mHand = glm::translate(mFore, { 0, -0.18f, 0 });
        mHand = glm::scale(mHand, glm::vec3(0.055f));
        if (hTex > 0) drwTex(spV, spC, mHand, hTex, 1);
        else drw(spV, spC, mHand, { 0.88f, 0.68f, 0.52f }, 1);
    }

    // 5. Legs — thigh + shin with knee bend
    for (float lx : {-0.13f, 0.13f}) {
        float swing = sinf(t * walkSpeed + (lx > 0 ? PI : 0.f)) * 0.35f;
        glm::mat4 mLeg = glm::translate(base, { lx, 1.08f, 0.f });
        mLeg = glm::rotate(mLeg, swing, { 1, 0, 0 });

        // Thigh
        glm::mat4 mThigh = glm::translate(mLeg, { 0.f, -0.24f, 0.f });
        glm::mat4 mThighS = glm::scale(mThigh, { 0.08f, 0.24f, 0.08f });
        if (lTex > 0) drwTex(cyV, cyC, mThighS, lTex, 1);
        else drw(cyV, cyC, mThighS, { 0.22f, 0.15f, 0.10f }, 1);

        // Shin (slight knee bend when walking)
        float kneeBend = max(0.f, sinf(t * walkSpeed + (lx > 0 ? PI : 0.f))) * 0.3f;
        glm::mat4 mShin = glm::translate(mThigh, { 0.f, -0.26f, 0.f });
        mShin = glm::rotate(mShin, kneeBend, { 1, 0, 0 });
        glm::mat4 mShinT = glm::translate(mShin, { 0.f, -0.18f, 0.f });
        glm::mat4 mShinS = glm::scale(mShinT, { 0.065f, 0.20f, 0.065f });
        if (lTex > 0) drwTex(cyV, cyC, mShinS, lTex, 1);
        else drw(cyV, cyC, mShinS, { 0.22f, 0.15f, 0.10f }, 1);

        // Boots
        glm::mat4 mBoot = glm::translate(mShinT, { 0.f, -0.22f, 0.06f });
        mBoot = glm::scale(mBoot, { 0.10f, 0.06f, 0.16f });
        if (bTex > 0) drwTex(bxV, bxC, mBoot, bTex, 1);
        else drw(bxV, bxC, mBoot, { 0.08f, 0.06f, 0.04f }, 1);
    }
}
static void drawFrog(glm::vec3 p, float sc, float t, int id)
{
    // Interaction: Progress: 0 to 10 units forward, then reset
    float cycleLen = 8.0f;
    float totalT = t + (float)id * 2.2f;
    float progress = fmodf(totalT * 0.85f, 10.0f);

    // Leap Animation (Parabolic)
    float leapFreq = 3.5f;
    float jump = max(0.0f, sinf(progress * leapFreq)) * 0.65f;

    // Fade out as it reaches the end (scaling to 0)
    float fade = 1.0f;
    if (progress > 8.0f) fade = 1.0f - (progress - 8.0f) / 2.0f;

    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, jump * sc, progress * sc));
    m = glm::scale(m, glm::vec3(fade * sc)); // Include scale in the fade

    // Body
    glm::mat4 body = glm::scale(m, { 0.35f, 0.22f, 0.45f });
    drwTex(spV, spC, body, texFrog, 7);


    // Eyes
    for (float ex : {-0.15f, 0.15f}) {
        glm::mat4 eye = glm::translate(m, { ex * sc, 0.18f * sc, 0.18f * sc });
        eye = glm::scale(eye, glm::vec3(sc * 0.08f));
        drw(spV, spC, eye, { 0, 0, 0 }, 0, true);
    }
}
// Helper: draw a block letter on a surface (flat facing +Z)
// Each letter is built from small white boxes at offset position
static void drawBlockLetter(glm::mat4 base, char ch, glm::vec3 col)
{
    float s = 0.028f; // pixel size
    // Simple 3x5 pixel font for N, S, E, W
    auto px = [&](int x, int y) {
        glm::mat4 m = glm::translate(base, { x * s * 2.f, y * s * 2.f, 0.f });
        m = glm::scale(m, { s, s, s * 0.5f });
        drw(bxV, bxC, m, col, 0, true);
        };
    switch (ch) {
    case 'N': // left col, right col, diagonal
        for (int y = 0; y < 5; y++) { px(0, y); px(2, y); }
        px(0, 4); px(1, 3); px(1, 2); px(2, 1); break;
    case 'S':
        px(0, 0); px(1, 0); px(2, 0); // bottom
        px(0, 1); px(0, 2); px(1, 2); px(2, 2); // mid
        px(2, 3); px(0, 4); px(1, 4); px(2, 4); break;
    case 'E':
        for (int y = 0; y < 5; y++) px(0, y);
        px(1, 0); px(2, 0); px(1, 2); px(2, 2); px(1, 4); px(2, 4); break;
    case 'W':
        for (int y = 0; y < 5; y++) { px(0, y); px(2, y); }
        px(1, 0); px(1, 1); break;
    }
}

void drawHelpSign(glm::vec3 p)
{
    glm::mat4 b = glm::translate(glm::mat4(1), p);

    // Post
    glm::mat4 post = glm::translate(b, { 0, 1.2f, 0 });
    post = glm::scale(post, { 0.08f, 1.20f, 0.08f });
    drw(bxV, bxC, post, { 0.4f, 0.3f, 0.15f });

    glm::vec3 plankCol = { 0.35f, 0.28f, 0.18f };
    glm::vec3 white = { 1.f, 1.f, 1.f };
    float t2 = (float)glfwGetTime();

    // 4 directional planks: N (forward/-Z), S (back/+Z), E (right/+X), W (left/-X)
    struct DirSign { float yRot; char letter; float yOff; };
    DirSign dirs[] = {
        { 0.f,            'N', 2.10f },  // facing +Z (toward player start)
        { glm::radians(180.f), 'S', 1.70f },
        { glm::radians(-90.f), 'E', 1.30f },
        { glm::radians(90.f),  'W', 0.90f }
    };
    for (auto& d : dirs) {
        glm::mat4 plank = glm::translate(b, { 0, d.yOff, 0 });
        plank = glm::rotate(plank, d.yRot, { 0, 1, 0 });
        plank = glm::rotate(plank, sinf(t2 * 0.6f + d.yOff) * 0.03f, { 0,0,1 });
        // Wooden plank
        glm::mat4 plankS = glm::scale(plank, { 0.55f, 0.18f, 0.04f });
        drw(bxV, bxC, plankS, plankCol);
        // Arrow
        glm::mat4 arrow = glm::translate(plank, { 0.35f, 0.f, 0.05f });
        arrow = glm::rotate(arrow, glm::radians(-90.f), { 0, 0, 1 });
        arrow = glm::scale(arrow, { 0.10f, 0.10f, 0.02f });
        drw(cnV, cnC, arrow, white);
        // Letter
        glm::mat4 letterBase = glm::translate(plank, { -0.25f, -0.06f, 0.05f });
        drawBlockLetter(letterBase, d.letter, white);
    }
}
static void drawRoadSideStones(const glm::vec3 WP[], int NWP)
{
    srand(42);
    for (int seg = 0; seg < NWP - 1; seg++)
    {
        glm::vec3 from = WP[seg], to = WP[seg + 1];
        float len = glm::length(to - from);
        glm::vec3 dir = glm::normalize(to - from);
        glm::vec3 perp = glm::normalize(glm::vec3(-dir.z, 0.f, dir.x));

        float spacing = 0.22f; // ????? ?????? ??? (??? ?.?? ???)
        int count = (int)(len / spacing);

        for (int i = 0; i < count; i++)
        {
            float t = (i + 0.5f) / (float)count;
            glm::vec3 center = from + dir * (t * len);

            for (int side : {-1, 1})
            {
                // ??????? ?? ?.? (width=3.4f means half-width=3.4)
                float borderDist = 3.4f + ((float)(rand() % 100)) / 100.f * 0.12f;
                glm::vec3 pos = center + perp * (float(side) * borderDist);

                // CROSSROADS (0, -5) ?? ???? ???? ??? ?? ??? (???? ??????????? ???????? ????)
                if (glm::distance(pos, glm::vec3(0.f, 0.013f, -5.f)) < 7.5f) continue;

                float sx = 0.11f + (rand() % 100) / 750.f;
                float sy = 0.08f + (rand() % 100) / 550.f;
                float sz = sx * (0.65f + (rand() % 100) / 250.f);
                float angle = ((float)(rand() % 628)) / 100.f;

                glm::mat4 m = glm::translate(glm::mat4(1), pos + glm::vec3(0, sy, 0));
                m = glm::rotate(m, angle, { 0, 1, 0 });
                m = glm::scale(m, { sx, sy, sz });

                float bri = 0.28f + (rand() % 100) / 400.f;
                drw(spV, spC, m, { bri, bri * 0.94f, bri * 0.88f });
            }
        }
    }
}
static void drawStump(glm::vec3 p, float r, float h)
{
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, h, 0));
    m = glm::scale(m, { r,h,r });
    drwTex(cyV, cyC, m, texWood, 7);
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, h * 2.f + 0.01f, 0));
    m = glm::scale(m, { r,0.04f,r });
    drwTex(cyV, cyC, m, texWood, 7);
}
static void drawFire(glm::vec3 p, float t)
{
    // ?. ?????? ??? (Logs)
    for (int i = 0; i < 4; i++) {
        float ang = i * (PI / 2.f);
        glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.05f, 0));
        m = glm::rotate(m, ang, { 0, 1, 0 });
        m = glm::rotate(m, glm::radians(80.f), { 1, 0, 0 });
        m = glm::scale(m, { 0.04f, 0.22f, 0.04f });
        drw(cyV, cyC, m, { 0.25f, 0.12f, 0.05f });
    }

    // ?. ?????? ?????? ???? (Flame Tongues)
    // ???????? ????? ??? (Cone) ??????? ???? ??????? ?? ????????? ??? ???? ??? ??
    int numTongues = 8;
    for (int i = 0; i < numTongues; i++) {
        float ang = (i * 2.0f * PI / numTongues) + (t * 2.0f); // ????? ???? ?????
        float flicker = sinf(t * 12.0f + i) * 0.1f + 0.9f; // ???????

        // ????? ?????? ??????? ????
        float dist = 0.08f * sinf(t * 3.0f + i);
        glm::vec3 fPos = p + glm::vec3(cosf(ang) * dist, 0.1f, sinf(ang) * dist);

        // ?? ???? (?????? ???? - ????/???)
        glm::mat4 m1 = glm::translate(glm::mat4(1), fPos + glm::vec3(0, 0.3f * flicker, 0));
        m1 = glm::rotate(m1, sinf(t * 5.f + i) * 0.3f, { 0,0,1 }); // ?????? ????
        m1 = glm::scale(m1, { 0.15f, 0.6f * flicker, 0.15f });
        drw(cnV, cnC, m1, { 1.0f, 0.35f, 0.0f }, 0, true);

        // ??? ??????? ???? (?????? ???? - ????/????)
        glm::mat4 m2 = glm::translate(glm::mat4(1), fPos + glm::vec3(0, 0.2f * flicker, 0));
        m2 = glm::scale(m2, { 0.08f, 0.35f * flicker, 0.08f });
        drw(cnV, cnC, m2, { 1.0f, 0.9f, 0.3f }, 0, true);
    }

    // ?. ????????? (Sparks)
    for (int i = 0; i < 6; i++) {
        float life = fmod(t * 0.7f + i * 0.2f, 1.2f);
        glm::mat4 sm = glm::translate(glm::mat4(1), p + glm::vec3(sinf(t * 5.f + i) * 0.1f, 0.4f + life, cosf(t * 4.f + i) * 0.1f));
        sm = glm::scale(sm, glm::vec3(0.02f * (1.2f - life)));
        drw(spV, spC, sm, { 1.0f, 0.7f, 0.2f }, 0, true);
    }
}
static void drawClouds(float t)
{
    if (!g_day) return; // ???? ??? ?????? ??

    struct CloudDef { float x, y, z, spd; int seed; };
    static const CloudDef clouds[] = {
        {  10.f, 47.f,  -30.f, 0.8f, 1 },
        { -15.f, 50.f,  -60.f, 0.6f, 2 },
        {  25.f, 45.f,  -90.f, 1.0f, 3 },
        { -20.f, 49.f, -120.f, 0.7f, 4 },
        {   5.f, 48.f, -150.f, 0.9f, 5 },
        {  30.f, 46.f, -180.f, 0.5f, 6 },
        { -30.f, 51.f,  -50.f, 0.8f, 7 },
        {  18.f, 47.f, -100.f, 0.6f, 8 },
    };

    for (auto& c : clouds)
    {
        // ??? ???? ???? X ???? ????
        float cx = c.x + fmodf(t * c.spd, 80.f) - 40.f;

        srand(c.seed);
        // ??????? ??? = ??????? overlapping sphere
        int blobs = 4 + (c.seed % 3);
        for (int b = 0; b < blobs; b++) {
            float bx = cx + (rand() % 100) / 20.f - 2.5f;
            float by = c.y + (rand() % 100) / 50.f - 1.f;
            float bz = c.z + (rand() % 100) / 15.f - 3.f;
            float bs = 1.8f + (rand() % 100) / 40.f;

            glm::mat4 m = glm::translate(glm::mat4(1), { bx, by, bz });
            m = glm::scale(m, { bs * 1.6f, bs * 0.7f, bs });
            // ????? ?? — ????? ???? ????, ????????? ??????
            glm::vec3 cc = g_rain
                ? glm::vec3(0.45f, 0.48f, 0.52f)
                : glm::vec3(0.96f, 0.97f, 1.00f);
            drw(spV, spC, m, cc);
        }
    }
}
static void drawBirds(float t)
{
    // ???? ???? ???
    if (!g_day) return;

    struct Flock { float cx, cy, cz, radius, speed, height; int count; };
    static const Flock flocks[] = {
        {  5.f, 39.f,  -40.f, 8.f, 0.4f, 0.f, 5 },
        { -10.f, 43.f, -90.f, 6.f, 0.6f, 0.f, 4 },
        {  15.f, 41.f,-140.f, 7.f, 0.5f, 0.f, 6 },
    };

    for (auto& fl : flocks)
    {
        for (int i = 0; i < fl.count; i++)
        {
            // ??????? ???? circle ? ????, phase offset ????? ??????
            float phase = t * fl.speed + i * (2.f * PI / fl.count);
            float bx = fl.cx + cosf(phase) * fl.radius;
            float bz = fl.cz + sinf(phase) * fl.radius * 0.5f;
            float by = fl.cy + sinf(phase * 2.f + i) * 0.8f; // ????-????

            // ????? ?????
            float wingFlap = sinf(t * 6.f + i * 1.3f) * 0.3f;

            // Body (????? elongated sphere)
            glm::mat4 body = glm::translate(glm::mat4(1), { bx, by, bz });
            // ???? ????? ???? ??? ???
            body = glm::rotate(body, phase + PI / 2.f, { 0, 1, 0 });
            body = glm::scale(body, { 0.08f, 0.06f, 0.22f });
            drw(spV, spC, body, { 0.12f, 0.10f, 0.10f });

            // ??? ????
            glm::mat4 wingL = glm::translate(glm::mat4(1), { bx, by, bz });
            wingL = glm::rotate(wingL, phase + PI / 2.f, { 0, 1, 0 });
            wingL = glm::rotate(wingL, wingFlap, { 0, 0, 1 });
            wingL = glm::translate(wingL, { -0.25f, 0.f, 0.f });
            wingL = glm::scale(wingL, { 0.25f, 0.02f, 0.10f });
            drw(bxV, bxC, wingL, { 0.12f, 0.10f, 0.10f });

            // ??? ????
            glm::mat4 wingR = glm::translate(glm::mat4(1), { bx, by, bz });
            wingR = glm::rotate(wingR, phase + PI / 2.f, { 0, 1, 0 });
            wingR = glm::rotate(wingR, -wingFlap, { 0, 0, 1 });
            wingR = glm::translate(wingR, { 0.25f, 0.f, 0.f });
            wingR = glm::scale(wingR, { 0.25f, 0.02f, 0.10f });
            drw(bxV, bxC, wingR, { 0.12f, 0.10f, 0.10f });
        }
    }
}
static void drawMedievalHall(glm::vec3 p, float facing)
{
    glm::mat4 b = glm::translate(glm::mat4(1), p);
    b = glm::rotate(b, facing, { 0, 1, 0 });
    glm::mat4 m;

    // ?? Color Palette ??????????????????????????????????????????????????????
    glm::vec3 wallDark = { 0.16f, 0.18f, 0.14f };  // ?????? ???? ?????? ??????
    glm::vec3 beamCol = { 0.20f, 0.13f, 0.07f };  // ???? ????? ??
    glm::vec3 plasterC = { 0.72f, 0.70f, 0.60f };  // ?????? plaster

    // ??????????????????????????????????????????????????????????????????????
    // 1. STONE FOUNDATION
    // ??????????????????????????????????????????????????????????????????????
    m = glm::translate(glm::mat4(1), { 0.f, 0.013f, -5.f });
    m = glm::scale(m, { 16.f, 0.012f, 16.f });
    drwTex(bxV, bxC, m, texStone, 8);

    // ??????????????????????????????????????????????????????????????????????
    // 2. MAIN WALLS — dark timber-frame, full perimeter
    // ??????????????????????????????????????????????????????????????????????
    // Upper plaster band
    m = glm::translate(b, { 0.f, 1.8f, 0.f });
    m = glm::scale(m, { 5.0f, 0.9f, 3.0f });
    drwTex(bxV, bxC, m, texWall, 8);

    // Lower dark panel (below mid-beam)
    m = glm::translate(b, { 0.f, 0.75f, 0.f });
    m = glm::scale(m, { 5.0f, 0.55f, 3.0f });
    drw(bxV, bxC, m, wallDark);

    // Mid horizontal beam
    m = glm::translate(b, { 0.f, 1.32f, 0.f });
    m = glm::scale(m, { 5.1f, 0.10f, 3.1f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Top beam (wall cap)
    m = glm::translate(b, { 0.f, 2.72f, 0.f });
    m = glm::scale(m, { 5.1f, 0.10f, 3.1f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Bottom base beam
    m = glm::translate(b, { 0.f, 0.40f, 0.f });
    m = glm::scale(m, { 5.1f, 0.10f, 3.1f });
    drwTex(bxV, bxC, m, texWood, 8);

    // ??????????????????????????????????????????????????????????????????????
    // 3. VERTICAL BEAMS — front and back
    // ??????????????????????????????????????????????????????????????????????
    for (float x : {-2.5f, -1.25f, 0.f, 1.25f, 2.5f}) {
        // Front face beams
        m = glm::translate(b, { x, 1.55f, 3.02f });
        m = glm::scale(m, { 0.09f, 1.35f, 0.06f });
        drwTex(bxV, bxC, m, texWood, 8);
        // Back face beams
        m = glm::translate(b, { x, 1.55f, -3.02f });
        m = glm::scale(m, { 0.09f, 1.35f, 0.06f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
    // Side vertical beams (left & right walls)
    for (float z : {-1.5f, 0.f, 1.5f}) {
        m = glm::translate(b, { 5.02f, 1.55f, z });
        m = glm::scale(m, { 0.06f, 1.35f, 0.09f });
        drwTex(bxV, bxC, m, texWood, 8);
        m = glm::translate(b, { -5.02f, 1.55f, z });
        m = glm::scale(m, { 0.06f, 1.35f, 0.09f });
        drwTex(bxV, bxC, m, texWood, 8);
    }

    // ??????????????????????????????????????????????????????????????????????
    // 4. DIAGONAL X-BEAMS — front gable (???? ???? ??????? ??? feature)
    // ??????????????????????????????????????????????????????????????????????
    // Left panel X
    m = glm::translate(b, { -1.88f, 1.55f, 3.03f });
    m = glm::rotate(m, glm::radians(38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    m = glm::translate(b, { -1.88f, 1.55f, 3.03f });
    m = glm::rotate(m, glm::radians(-38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Right panel X
    m = glm::translate(b, { 1.88f, 1.55f, 3.03f });
    m = glm::rotate(m, glm::radians(38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    m = glm::translate(b, { 1.88f, 1.55f, 3.03f });
    m = glm::rotate(m, glm::radians(-38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Back gable X-beams (same pattern)
    m = glm::translate(b, { -1.88f, 1.55f, -3.03f });
    m = glm::rotate(m, glm::radians(38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    m = glm::translate(b, { -1.88f, 1.55f, -3.03f });
    m = glm::rotate(m, glm::radians(-38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    m = glm::translate(b, { 1.88f, 1.55f, -3.03f });
    m = glm::rotate(m, glm::radians(38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);
    m = glm::translate(b, { 1.88f, 1.55f, -3.03f });
    m = glm::rotate(m, glm::radians(-38.f), { 0,0,1 });
    m = glm::scale(m, { 0.07f, 1.5f, 0.055f });
    drwTex(bxV, bxC, m, texWood, 8);

    // ??????????????????????????????????????????????????????????????????????
    // 5. MAIN ROOF — ??? steep, ????? overhang (???? dominant feature)
    // ??????????????????????????????????????????????????????????????????????
    m = glm::translate(b, { 0.f, 2.82f, 0.f });
    m = glm::scale(m, { 6.2f, 3.8f, 4.0f });  // ??? overhang ???? scale ???????
    drwTex(rfV, rfC, m, texRoof, 8);

    // Roof ridge beam (????? ????? ???)
    m = glm::translate(b, { 0.f, 6.62f, 0.f });
    m = glm::scale(m, { 6.3f, 0.10f, 0.15f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Roof edge trim — front & back gable edges
    for (float rz : {-4.02f, 4.02f}) {
        m = glm::translate(b, { -1.55f, 4.75f, rz });
        m = glm::rotate(m, glm::radians(32.5f), { 0,0,1 });
        m = glm::scale(m, { 3.6f, 0.10f, 0.10f });
        drwTex(bxV, bxC, m, texWood, 8);
        m = glm::translate(b, { 1.55f, 4.75f, rz });
        m = glm::rotate(m, glm::radians(-32.5f), { 0,0,1 });
        m = glm::scale(m, { 3.6f, 0.10f, 0.10f });
        drwTex(bxV, bxC, m, texWood, 8);
    }

    // ??????????????????????????????????????????????????????????????????????
    // 6. FRONT GABLE WINDOW (??? ??????????? ????-?)
    // ??????????????????????????????????????????????????????????????????????
    m = glm::translate(b, { 0.f, 3.5f, 3.04f });
    m = glm::scale(m, { 0.80f, 0.65f, 0.04f });
    drwTex(bxV, bxC, m, texWindows, 7);
    // Window arch top
    m = glm::translate(b, { 0.f, 4.15f, 3.04f });
    m = glm::scale(m, { 0.80f, 0.35f, 0.04f });
    drwTex(spV, spC, m, texWindowArch, 7);

    // ??????????????????????????????????????????????????????????????????????
    // 7. FRONT WINDOWS (ground floor)
    // ??????????????????????????????????????????????????????????????????????
    for (float wx : {-1.5f, 1.0f}) {
        m = glm::translate(b, { wx, 1.55f, 3.02f });
        m = glm::scale(m, { 0.30f, 0.38f, 0.04f });
        drwTex(bxV, bxC, m, texWindows, 7);
    }

    // ??????????????????????????????????????????????????????????????????????
    // 8. LEFT PORCH (???? verandah — ????? ??? ???? ???? ??????)
    // ??????????????????????????????????????????????????????????????????????
    // Porch posts (4??)
    for (float pz : {-1.4f, 1.4f}) {
        m = glm::translate(b, { -5.9f, 1.3f, pz });
        m = glm::scale(m, { 0.12f, 1.3f, 0.12f });
        drwTex(cyV, cyC, m, texWood, 8);
    }
    // Porch beam (horizontal, posts ?? ????)
    m = glm::translate(b, { -5.9f, 2.65f, 0.f });
    m = glm::scale(m, { 0.12f, 0.10f, 3.0f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Connection beam (main wall ???? posts ???????)
    m = glm::translate(b, { -5.5f, 2.65f, 0.f });
    m = glm::scale(m, { 1.0f, 0.10f, 0.10f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Porch lean-to roof
    m = glm::translate(b, { -5.55f, 2.55f, 0.f });
    m = glm::rotate(m, glm::radians(12.f), { 0, 0, 1 });
    m = glm::scale(m, { 1.4f, 0.95f, 3.2f });
    drwTex(rfV, rfC, m, texRoof, 8);
    // Porch floor
    m = glm::translate(b, { -5.55f, 0.37f, 0.f });
    m = glm::scale(m, { 1.2f, 0.06f, 2.8f });
    drwTex(bxV, bxC, m, texWood, 8);

    // ??????????????????????????????????????????????????????????????????????
    // 9. RIGHT SIDE EXTENSION (????? ??????? ??? ???)
    // ??????????????????????????????????????????????????????????????????????
    // Small side wall
    m = glm::translate(b, { 5.9f, 1.1f, 0.f });
    m = glm::scale(m, { 0.85f, 1.1f, 2.2f });
    drwTex(bxV, bxC, m, texWall, 8);
    // Side lean-to roof
    m = glm::translate(b, { 5.8f, 2.25f, 0.f });
    m = glm::rotate(m, glm::radians(-10.f), { 0, 0, 1 });
    m = glm::scale(m, { 1.2f, 0.9f, 2.6f });
    drwTex(rfV, rfC, m, texRoof, 8);

    // ??????????????????????????????????????????????????????????????????????
    // 10. DOOR (?????? ???????)
    // ??????????????????????????????????????????????????????????????????????
    m = glm::translate(b, { -2.5f, 1.0f, 3.02f });
    m = glm::scale(m, { 0.38f, 0.80f, 0.04f });
    drwTex(bxV, bxC, m, texWood, 7);
    // Door arch
    m = glm::translate(b, { -2.5f, 1.82f, 3.02f });
    m = glm::scale(m, { 0.38f, 0.28f, 0.04f });
    drwTex(spV, spC, m, texWindowArch, 7);
    // Door frame
    m = glm::translate(b, { -2.5f, 1.0f, 3.03f });
    m = glm::scale(m, { 0.44f, 0.85f, 0.03f });
    drw(bxV, bxC, m, beamCol);

    // ??????????????????????????????????????????????????????????????????????
    // 11. STONE STEPS (????? ?????)
    // ??????????????????????????????????????????????????????????????????????
    for (int si = 0; si < 3; si++) {
        m = glm::translate(b, { -2.5f, 0.08f + si * 0.13f, 3.12f + si * 0.18f });
        m = glm::scale(m, { 0.50f, 0.07f, 0.18f });
        drwTex(bxV, bxC, m, texStone, 8);
    }

    // ??????????????????????????????????????????????????????????????????????
    // 12. DECORATIVE ROOF SUPPORT BEAMS (eave brackets)
    // ??????????????????????????????????????????????????????????????????????
    for (float bx : {-2.5f, 0.f, 2.5f}) {
        // Front eave
        m = glm::translate(b, { bx, 2.75f, 3.55f });
        m = glm::rotate(m, glm::radians(-35.f), { 1,0,0 });
        m = glm::scale(m, { 0.09f, 0.10f, 0.55f });
        drwTex(bxV, bxC, m, texWood, 8);
        // Back eave
        m = glm::translate(b, { bx, 2.75f, -3.55f });
        m = glm::rotate(m, glm::radians(35.f), { 1,0,0 });
        m = glm::scale(m, { 0.09f, 0.10f, 0.55f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
}

static void drawTent(glm::vec3 p, float facing)
{
    glm::mat4 base = glm::translate(glm::mat4(1), p);
    base = glm::rotate(base, facing, { 0, 1, 0 });

    // ????? ???????
    glm::vec3 fabricLight = { 0.45f, 0.35f, 0.25f };  // ????? ??????
    glm::vec3 fabricMid = { 0.35f, 0.25f, 0.15f };  // ?????? ??????
    glm::vec3 fabricDark = { 0.25f, 0.15f, 0.08f };  // ??? ??????
    glm::vec3 poleColor = { 0.32f, 0.21f, 0.10f };

    glm::vec3 interiorDark = { 0.01f, 0.01f, 0.015f }; // ?????? ??????? ???

    // ?? ?. ???? ??? (Body) ??
    glm::mat4 m = glm::translate(base, { 0.0f, 0.0f, 0.0f });
    m = glm::scale(m, { 1.4f, 1.6f, 2.2f });
    drw(rfV, rfC, m, fabricMid);

    // ?? ?. ?????? ??????? ??? (Interior Room) ??
    // ???? ???? ????? ??? ???? ??? ????? ????? ??? ?????? ????? ??? ???? ????
    glm::mat4 interior = glm::translate(base, { 0.0f, 0.01f, 0.0f });
    interior = glm::scale(interior, { 1.35f, 1.55f, 2.15f });
    drw(rfV, rfC, interior, interiorDark);

    // ?? ?. ????? ??? ??????? (Ridge Strip) ??
    glm::mat4 ridgeStrip = glm::translate(base, { 0.0f, 1.58f, 0.0f });
    ridgeStrip = glm::scale(ridgeStrip, { 0.12f, 0.12f, 2.25f });
    drw(bxV, bxC, ridgeStrip, fabricLight);

    // ?? ?. ??? ????? ??????? (Left Slope) ??
    glm::mat4 leftPanel = glm::translate(base, { -0.72f, 0.78f, 0.0f });
    leftPanel = glm::rotate(leftPanel, glm::radians(-32.0f), { 0, 0, 1 });
    leftPanel = glm::scale(leftPanel, { 0.04f, 1.55f, 2.18f });
    drw(bxV, bxC, leftPanel, fabricDark);

    // ?? ?. ??? ????? ??????? (Right Slope) ??
    glm::mat4 rightPanel = glm::translate(base, { 0.72f, 0.78f, 0.0f });
    rightPanel = glm::rotate(rightPanel, glm::radians(32.0f), { 0, 0, 1 });
    rightPanel = glm::scale(rightPanel, { 0.04f, 1.55f, 2.18f });
    drw(bxV, bxC, rightPanel, fabricLight);

    // ?? ?. ?????? ????? (Back Wall) ??
    glm::mat4 back = glm::translate(base, { 0.0f, 0.0f, -2.21f });
    back = glm::scale(back, { 1.4f, 1.6f, 0.05f });
    drw(rfV, rfC, back, fabricDark);

    // ?? ?. ?????? ??????????/???? (The Door Gap) ??
    // ?????? ????? ???? ???? ??????? ?? ?????? ????? ?????? ??????
    glm::mat4 door = glm::translate(base, { 0.0f, 0.02f, 2.21f });
    door = glm::scale(door, { 0.65f, 0.95f, 0.02f }); // ????? ????
    drw(rfV, rfC, door, { 0.005f, 0.005f, 0.008f }); // ????? ????

    // ?? ?. ???????? ??? (Floor) ??
    glm::mat4 floor = glm::translate(base, { 0.0f, 0.018f, 0.0f });
    floor = glm::scale(floor, { 1.15f, 0.02f, 2.05f });
    drw(bxV, bxC, floor, { 0.14f, 0.11f, 0.06f });

    // ?? ?. ???????? ????????? ??????? (Horizontal Bands) ??
    for (float zb : {-0.6f, 0.6f}) {
        glm::mat4 band = glm::translate(base, { 0.0f, 0.75f, zb });
        band = glm::scale(band, { 1.42f, 0.08f, 0.22f });
        drw(rfV, rfC, band, fabricDark);
    }

    // ?? ??. ??? ??? ????? (Ropes & Pegs) ??
    for (float z : {-0.7f, 0.7f}) {
        for (float xs : {-1.0f, 1.0f}) {
            glm::mat4 rope = glm::translate(base, { xs * 0.60f, 0.52f, z });
            rope = glm::rotate(rope, glm::radians(xs > 0 ? 38.0f : -38.0f), { 0, 0, 1 });
            rope = glm::scale(rope, { 0.012f, 0.80f, 0.012f });
            drw(cyV, cyC, rope, { 0.78f, 0.74f, 0.56f });

            glm::mat4 peg = glm::translate(base, { xs * 1.08f, 0.07f, z });
            peg = glm::rotate(peg, glm::radians(xs > 0 ? 15.0f : -15.0f), { 0, 0, 1 });
            peg = glm::scale(peg, { 0.025f, 0.14f, 0.025f });
            drw(cyV, cyC, peg, poleColor);
        }
    }
}
static void drawBench(glm::vec3 p, float angle)
{
    glm::mat4 base = glm::translate(glm::mat4(1), p);
    base = glm::rotate(base, angle, { 0,1,0 });
    glm::mat4 m = glm::translate(base, { 0,0.46f,0 });
    m = glm::scale(m, { 0.82f,0.06f,0.24f });
    drw(bxV, bxC, m, { 0.30f,0.18f,0.09f });
    m = glm::translate(base, { 0,0.78f,-0.20f });
    m = glm::scale(m, { 0.82f,0.24f,0.05f });
    drw(bxV, bxC, m, { 0.30f,0.18f,0.09f });
    for (int xi : {-1, 1}) for (int zi : {-1, 1}) {
        m = glm::translate(base, { xi * 0.70f,0.22f,zi * 0.16f });
        m = glm::scale(m, { 0.05f,0.22f,0.05f });
        drw(bxV, bxC, m, { 0.24f,0.14f,0.07f });
    }
}
static void drawMoon(glm::vec3 p)
{
    // ??? ???? - ??? Full Moon ?????? ????? ???? ???? ???? ??? ???
    glm::mat4 m = glm::translate(glm::mat4(1), p);
    m = glm::scale(m, { 2.8f, 2.8f, 2.8f });

    // ?????? ????? ?????? ?????? (??????) ???? ?????
    drw(spV, spC, m, { 0.98f, 0.98f, 0.92f }, 0, true);

    // ??????? ????????? (?? ???? ???? ???) ???? ???? ??????
}
static void drawLampPost(glm::vec3 p)
{
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.08f, 0));
    m = glm::scale(m, { 0.28f,0.08f,0.28f });
    drw(bxV, bxC, m, { 0.20f,0.18f,0.16f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.35f, 0));
    m = glm::scale(m, { 0.18f,0.28f,0.18f });
    drw(cyV, cyC, m, { 0.18f,0.16f,0.14f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 2.8f, 0));
    m = glm::scale(m, { 0.055f,2.5f,0.055f });
    drw(cyV, cyC, m, { 0.16f,0.15f,0.13f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.0f, 0));
    m = glm::scale(m, { 0.6f,0.05f,0.05f });
    drw(bxV, bxC, m, { 0.16f,0.15f,0.13f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.15f, 0));
    m = glm::scale(m, { 0.24f,0.28f,0.24f });
    drw(bxV, bxC, m, { 0.14f,0.13f,0.11f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.48f, 0));
    m = glm::scale(m, { 0.26f,0.08f,0.26f });
    drw(bxV, bxC, m, { 0.14f,0.13f,0.11f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.15f, 0));
    m = glm::scale(m, { 0.10f,0.14f,0.10f });
    glm::vec3 lampGlow = g_day ? glm::vec3(0.f) : glm::vec3(1.f, 0.95f, 0.65f);
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.15f, 0));
    m = glm::scale(m, { 0.38f,0.38f,0.38f });
    drw(spV, spC, m, lampGlow, 0, !g_day);
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 4.72f, 0));
    m = glm::scale(m, { 0.70f,0.55f,0.70f });
    drw(cnV, cnC, m, glm::vec3(1.f, 0.85f, 0.38f) * 0.055f, 0, true);
}
static void drawBarrel(glm::vec3 p)
{
    // Wood cylinder
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.52f, 0));
    m = glm::scale(m, { 0.36f,0.52f,0.36f });
    drwTex(cyV, cyC, m, texWood, 7);

    // 3 Metal bands rings around the barrel
    for (float ry : {-0.3f, 0.0f, 0.3f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.52f + ry, 0));
        m = glm::scale(m, { 0.38f, 0.035f, 0.38f }); // Slightly wider
        drw(cyV, cyC, m, { 0.18f, 0.18f, 0.18f }); // Dark iron band
    }

    // Inner depth (top and bottom caps)
    for (float ry : {0.22f, -0.12f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.52f + ry, 0));
        m = glm::scale(m, { 0.40f,0.05f,0.40f });
        drw(cyV, cyC, m, { 0.50f,0.36f,0.16f });
    }
}
// =============================================================================
// Disney Two-Story House  –  whimsical, colourful, with two accessible rooms
// Ground floor: living room (enterable via front door, door frame corridor kept
//               traversable by checkObs).
// Upper floor:  bedroom (reached through interior stairwell opening).
// =============================================================================
static void drawDisneyHouse(glm::vec3 p, float facing, float sx = 1.f,
    bool flipDoor = false,
    glm::vec3 wallTint = { 1.f, 1.f, 1.f })
{
    glm::mat4 b = glm::translate(glm::mat4(1), p);
    b = glm::rotate(b, facing, { 0, 1, 0 });
    glm::mat4 m;

    // Disney pastel tint colours (multiplied with texture)
    glm::vec3 creamWall = { 1.00f, 0.97f, 0.88f };
    glm::vec3 lavenderWall = { 0.88f, 0.84f, 1.00f };
    glm::vec3 coralTrim = { 0.96f, 0.55f, 0.36f };
    glm::vec3 skyBlueWin = { 0.52f, 0.78f, 0.95f };
    glm::vec3 roseRoof = { 0.82f, 0.26f, 0.38f };
    glm::vec3 tealDoor = { 0.15f, 0.60f, 0.55f };
    glm::vec3 goldTrim = { 0.95f, 0.80f, 0.20f };
    glm::vec3 stoneBase = { 0.68f, 0.62f, 0.55f };

    // Resolve runtime textures (fall back gracefully)
    GLuint tWall = (texHouse > 0) ? texHouse : (texWall > 0 ? texWall : 0);
    GLuint tRoof = (texRoof > 0) ? texRoof : 0;
    GLuint tWood = (texWood > 0) ? texWood : 0;
    GLuint tStone = (texStone > 0) ? texStone : 0;
    GLuint tWin = (texWindows > 0) ? texWindows : 0;
    GLuint tPlank = (texPlanks > 0) ? texPlanks : tWood;

    // ------------------------------------------------------------------ //
    // 0.  STONE FOUNDATION
    // ------------------------------------------------------------------ //
    m = glm::translate(b, { 0.0f, 0.28f, 0.0f });
    m = glm::scale(m, { sx * 2.65f, 0.28f, 2.35f });
    u("objectColor", stoneBase);
    drwTex(bxV, bxC, m, tStone, 8);
    u("objectColor", glm::vec3(1.f));
    // Coral belt
    m = glm::translate(b, { 0.0f, 0.52f, 0.0f });
    m = glm::scale(m, { sx * 2.68f, 0.06f, 2.38f });
    drw(bxV, bxC, m, coralTrim, 0);

    // ------------------------------------------------------------------ //
    // 1.  GROUND FLOOR WALLS  (textured cream plaster)
    // ------------------------------------------------------------------ //
    float gfBot = 0.55f, gfTop = 2.40f, gfMid = (gfBot + gfTop) * 0.5f, gfH = (gfTop - gfBot) * 0.5f;

    m = glm::translate(b, { 0.0f, gfMid, 0.0f });
    m = glm::scale(m, { sx * 2.55f, gfH, 2.25f });
    u("objectColor", creamWall);
    drwTex(bxV, bxC, m, tWall, 8);
    u("objectColor", glm::vec3(1.f));

    // Wainscot lower plank band
    m = glm::translate(b, { 0.0f, 0.85f, 0.0f });
    m = glm::scale(m, { sx * 2.58f, 0.18f, 2.28f });
    u("objectColor", coralTrim * 0.85f);
    drwTex(bxV, bxC, m, tPlank, 8);
    u("objectColor", glm::vec3(1.f));

    // Vertical timber beams
    for (float x : { -2.55f, -1.28f, 0.0f, 1.28f, 2.55f }) {
        m = glm::translate(b, { x * sx, gfMid, 2.27f });
        m = glm::scale(m, { 0.07f, gfH, 0.06f });
        u("objectColor", coralTrim);
        drwTex(bxV, bxC, m, tWood, 8);
        m = glm::translate(b, { x * sx, gfMid, -2.27f });
        m = glm::scale(m, { 0.07f, gfH, 0.06f });
        drwTex(bxV, bxC, m, tWood, 8);
        u("objectColor", glm::vec3(1.f));
    }

    // Floor-divider gold belt
    m = glm::translate(b, { 0.0f, 2.42f, 0.0f });
    m = glm::scale(m, { sx * 2.80f, 0.14f, 2.50f });
    drw(bxV, bxC, m, goldTrim, 0);

    // ------------------------------------------------------------------ //
    // 2.  SECOND FLOOR WALLS  (textured lavender plaster, overhang)
    // ------------------------------------------------------------------ //
    float sfBot = 2.56f, sfTop = 4.62f, sfMid = (sfBot + sfTop) * 0.5f, sfH = (sfTop - sfBot) * 0.5f;

    m = glm::translate(b, { 0.0f, sfMid, 0.0f });
    m = glm::scale(m, { sx * 2.75f, sfH, 2.45f });
    u("objectColor", lavenderWall);
    drwTex(bxV, bxC, m, tWall, 8);
    u("objectColor", glm::vec3(1.f));

    // Diagonal decorative timber panels
    for (float rsx : { -1.f, 1.f }) {
        float cx = 1.90f * sx * rsx;
        for (float rz : { 2.47f, -2.47f }) {
            m = glm::translate(b, { cx, sfMid, rz });
            m = glm::rotate(m, glm::radians(rsx * 30.f), { 0, 0, 1 });
            m = glm::scale(m, { 0.06f, sfH * 1.2f, 0.05f });
            u("objectColor", coralTrim);
            drwTex(bxV, bxC, m, tWood, 8);
            m = glm::translate(b, { cx, sfMid, rz });
            m = glm::rotate(m, glm::radians(-rsx * 30.f), { 0, 0, 1 });
            m = glm::scale(m, { 0.06f, sfH * 1.2f, 0.05f });
            drwTex(bxV, bxC, m, tWood, 8);
            u("objectColor", glm::vec3(1.f));
        }
    }

    // Upper gold trim band
    m = glm::translate(b, { 0.0f, 4.64f, 0.0f });
    m = glm::scale(m, { sx * 2.80f, 0.12f, 2.50f });
    drw(bxV, bxC, m, goldTrim, 0);

    // ------------------------------------------------------------------ //
    // 3.  INTERIOR — GROUND FLOOR (living room)
    // ------------------------------------------------------------------ //
    // Parquet floor
    m = glm::translate(b, { 0.0f, 0.57f, 0.0f });
    m = glm::scale(m, { sx * 2.40f, 0.06f, 2.10f });
    drwTex(bxV, bxC, m, tWood, 8);

    // Ceiling / upper floor base (wood planks)
    m = glm::translate(b, { 0.0f, 2.42f, 0.0f });
    m = glm::scale(m, { sx * 2.45f, 0.08f, 2.15f });
    drwTex(bxV, bxC, m, tWood, 8);

    // Interior walls
    m = glm::translate(b, { 0.0f, 1.50f, -2.12f });
    m = glm::scale(m, { sx * 2.40f, 0.90f, 0.06f });
    u("objectColor", creamWall);
    drwTex(bxV, bxC, m, tWall, 8);
    u("objectColor", glm::vec3(1.f));
    for (float xs : { -1.f, 1.f }) {
        m = glm::translate(b, { xs * sx * 2.38f, 1.50f, 0.0f });
        m = glm::scale(m, { 0.06f, 0.90f, 2.10f });
        u("objectColor", creamWall);
        drwTex(bxV, bxC, m, tWall, 8);
        u("objectColor", glm::vec3(1.f));
    }

    // Fireplace
    m = glm::translate(b, { 0.0f, 0.72f, -2.10f });
    m = glm::scale(m, { 0.40f, 0.38f, 0.10f });
    u("objectColor", glm::vec3(0.22f, 0.20f, 0.18f));
    drwTex(bxV, bxC, m, tStone, 8);
    u("objectColor", glm::vec3(1.f));
    m = glm::translate(b, { 0.0f, 1.12f, -2.10f });
    m = glm::scale(m, { 0.48f, 0.08f, 0.12f });
    u("objectColor", stoneBase);
    drwTex(bxV, bxC, m, tStone, 8);
    u("objectColor", glm::vec3(1.f));

    // Table + legs
    m = glm::translate(b, { sx * 0.90f, 0.90f, -1.60f });
    m = glm::scale(m, { 0.38f, 0.06f, 0.28f });
    drwTex(bxV, bxC, m, tWood, 8);
    for (float tx2 : { -0.30f, 0.30f }) for (float tz : { -0.20f, 0.20f }) {
        m = glm::translate(b, { sx * (0.90f + tx2), 0.72f, -1.60f + tz });
        m = glm::scale(m, { 0.04f, 0.18f, 0.04f });
        drwTex(cyV, cyC, m, tWood, 8);
    }

    // ------------------------------------------------------------------ //
    // 4.  INTERIOR — UPPER FLOOR (bedroom)
    // ------------------------------------------------------------------ //
    m = glm::translate(b, { 0.0f, 3.55f, -2.35f });
    m = glm::scale(m, { sx * 2.60f, 0.90f, 0.06f });
    u("objectColor", lavenderWall);
    drwTex(bxV, bxC, m, tWall, 8);
    u("objectColor", glm::vec3(1.f));
    for (float xs : { -1.f, 1.f }) {
        m = glm::translate(b, { xs * sx * 2.58f, 3.55f, 0.0f });
        m = glm::scale(m, { 0.06f, 0.90f, 2.32f });
        u("objectColor", lavenderWall);
        drwTex(bxV, bxC, m, tWall, 8);
        u("objectColor", glm::vec3(1.f));
    }

    // Bed (fabric = plain colour, frame = wood)
    m = glm::translate(b, { sx * 0.70f, 2.72f, -1.90f });
    m = glm::scale(m, { 0.50f, 0.16f, 0.72f });
    drw(bxV, bxC, m, { 0.85f, 0.88f, 1.00f }, 0);
    m = glm::translate(b, { sx * 0.70f, 2.98f, -2.40f });
    m = glm::scale(m, { 0.50f, 0.34f, 0.06f });
    u("objectColor", glm::vec3(0.96f, 0.82f, 0.82f));
    drwTex(bxV, bxC, m, tWood, 8);
    u("objectColor", glm::vec3(1.f));

    // Bookshelf + coloured books
    m = glm::translate(b, { -sx * 0.80f, 3.00f, -2.30f });
    m = glm::scale(m, { 0.38f, 0.50f, 0.12f });
    drwTex(bxV, bxC, m, tWood, 8);
    for (int bk = 0; bk < 5; bk++) {
        glm::vec3 bkc = (bk % 2 == 0) ? glm::vec3(0.70f, 0.20f, 0.25f) : glm::vec3(0.20f, 0.40f, 0.70f);
        m = glm::translate(b, { -sx * (0.97f - bk * 0.14f), 3.06f, -2.24f });
        m = glm::scale(m, { 0.06f, 0.36f, 0.04f });
        drw(bxV, bxC, m, bkc, 0);
    }

    // Stairwell dark slot
    m = glm::translate(b, { -sx * 1.80f, 2.50f, 1.50f });
    m = glm::scale(m, { 0.36f, 0.08f, 0.50f });
    drw(bxV, bxC, m, { 0.12f, 0.10f, 0.08f }, 0);

    // ------------------------------------------------------------------ //
    // 5.  ROOFS — main gable + two turrets + dormers
    // ------------------------------------------------------------------ //
    // Main steeply pitched gable (textured)
    m = glm::translate(b, { 0.0f, 4.76f, 0.0f });
    m = glm::scale(m, { sx * 2.90f, 2.80f, 2.65f });
    u("objectColor", roseRoof);
    drwTex(rfV, rfC, m, tRoof, 8);
    u("objectColor", glm::vec3(1.f));

    // Ridge line
    m = glm::translate(b, { 0.0f, 7.60f, 0.0f });
    m = glm::scale(m, { sx * 2.92f, 0.08f, 0.08f });
    drw(bxV, bxC, m, goldTrim, 0);

    // Left turret
    {
        float tx = -sx * 2.35f;
        m = glm::translate(b, { tx, 4.00f, -1.60f });
        m = glm::scale(m, { 0.55f, 2.20f, 0.55f });
        u("objectColor", lavenderWall);
        drwTex(cyV, cyC, m, tWall, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { tx, 6.22f, -1.60f });
        m = glm::scale(m, { 0.68f, 1.80f, 0.68f });
        u("objectColor", roseRoof * 0.85f);
        drwTex(cnV, cnC, m, tRoof, 8);
        u("objectColor", glm::vec3(1.f));
        // Window
        m = glm::translate(b, { tx, 4.80f, -1.60f + 0.57f });
        m = glm::scale(m, { 0.18f, 0.28f, 0.04f });
        if (tWin > 0) drwTex(bxV, bxC, m, tWin, 7);
        else drw(bxV, bxC, m, skyBlueWin, 0, !g_day);
    }
    // Right turret
    {
        float tx = sx * 2.35f;
        m = glm::translate(b, { tx, 3.70f, 1.60f });
        m = glm::scale(m, { 0.48f, 1.90f, 0.48f });
        u("objectColor", lavenderWall);
        drwTex(cyV, cyC, m, tWall, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { tx, 5.62f, 1.60f });
        m = glm::scale(m, { 0.60f, 1.50f, 0.60f });
        u("objectColor", roseRoof * 0.85f);
        drwTex(cnV, cnC, m, tRoof, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { tx, 4.40f, 1.60f + 0.50f });
        m = glm::scale(m, { 0.16f, 0.24f, 0.04f });
        if (tWin > 0) drwTex(bxV, bxC, m, tWin, 7);
        else drw(bxV, bxC, m, skyBlueWin, 0, !g_day);
    }

    // Dormers
    for (float dx2 : { -sx * 1.10f, sx * 1.10f }) {
        m = glm::translate(b, { dx2, 5.90f, 2.30f });
        m = glm::scale(m, { 0.45f, 0.38f, 0.30f });
        u("objectColor", creamWall);
        drwTex(bxV, bxC, m, tWall, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { dx2, 6.30f, 2.30f });
        m = glm::scale(m, { 0.50f, 0.42f, 0.32f });
        u("objectColor", roseRoof);
        drwTex(rfV, rfC, m, tRoof, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { dx2, 5.90f, 2.62f });
        m = glm::scale(m, { 0.28f, 0.28f, 0.04f });
        if (tWin > 0) drwTex(bxV, bxC, m, tWin, 7);
        else drw(bxV, bxC, m, skyBlueWin, 0, !g_day);
    }

    // ------------------------------------------------------------------ //
    // 6.  CHIMNEYS (brick/stone textured)
    // ------------------------------------------------------------------ //
    for (float cxOff : { sx * 1.55f, -sx * 0.80f }) {
        m = glm::translate(b, { cxOff, 6.50f, -0.70f });
        m = glm::scale(m, { 0.20f, 1.50f, 0.20f });
        u("objectColor", stoneBase);
        drwTex(bxV, bxC, m, tStone, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { cxOff, 8.05f, -0.70f });
        m = glm::scale(m, { 0.24f, 0.10f, 0.24f });
        drw(bxV, bxC, m, { 0.28f, 0.26f, 0.24f }, 0);
    }

    // ------------------------------------------------------------------ //
    // 7.  FRONT DOOR  (teal wood + stone arch)
    // ------------------------------------------------------------------ //
    float doorX = flipDoor ? sx * 0.85f : -sx * 0.85f;

    // Stone porch steps
    for (int si = 0; si < 4; si++) {
        m = glm::translate(b, { doorX, 0.10f + si * 0.13f, 2.30f + si * 0.20f });
        m = glm::scale(m, { 0.70f - si * 0.06f, 0.07f, 0.20f });
        u("objectColor", stoneBase);
        drwTex(bxV, bxC, m, tStone, 8);
        u("objectColor", glm::vec3(1.f));
    }

    // Porch canopy slab + mini-roof
    m = glm::translate(b, { doorX, 2.05f, 2.55f });
    m = glm::scale(m, { 0.70f, 0.06f, 0.40f });
    drw(bxV, bxC, m, coralTrim, 0);
    m = glm::translate(b, { doorX, 2.05f, 2.55f });
    m = glm::scale(m, { 0.72f, 0.40f, 0.42f });
    u("objectColor", roseRoof);
    drwTex(rfV, rfC, m, tRoof, 8);
    u("objectColor", glm::vec3(1.f));

    // Door frame (stone)
    m = glm::translate(b, { doorX, 1.30f, 2.28f });
    m = glm::scale(m, { 0.46f, 1.00f, 0.06f });
    u("objectColor", stoneBase);
    drwTex(bxV, bxC, m, tStone, 8);
    u("objectColor", glm::vec3(1.f));

    // Door panel (teal wood)
    m = glm::translate(b, { doorX, 1.28f, 2.30f });
    m = glm::scale(m, { 0.40f, 0.92f, 0.05f });
    u("objectColor", tealDoor);
    drwTex(bxV, bxC, m, tWood, 7);
    u("objectColor", glm::vec3(1.f));

    // Round fanlight window above door
    m = glm::translate(b, { doorX, 2.20f, 2.30f });
    m = glm::scale(m, { 0.22f, 0.22f, 0.04f });
    if (tWin > 0) drwTex(spV, spC, m, tWin, 7);
    else drw(spV, spC, m, skyBlueWin, 0, !g_day);

    // Door knob
    m = glm::translate(b, { doorX + sx * 0.24f, 1.28f, 2.33f });
    m = glm::scale(m, { 0.04f, 0.04f, 0.04f });
    drw(spV, spC, m, goldTrim, 0);

    // ------------------------------------------------------------------ //
    // 8.  GROUND FLOOR WINDOWS  (textured panes + coral shutters)
    // ------------------------------------------------------------------ //
    for (float wx : { -sx * 1.35f, sx * 1.35f }) {
        // Sill (stone)
        m = glm::translate(b, { wx, 1.28f, 2.28f });
        m = glm::scale(m, { 0.44f, 0.06f, 0.12f });
        u("objectColor", stoneBase);
        drwTex(bxV, bxC, m, tStone, 8);
        u("objectColor", glm::vec3(1.f));
        // Pane
        m = glm::translate(b, { wx, 1.52f, 2.29f });
        m = glm::scale(m, { 0.34f, 0.44f, 0.04f });
        if (tWin > 0) drwTex(bxV, bxC, m, tWin, 7);
        else drw(bxV, bxC, m, skyBlueWin, 0, !g_day);
        // Arch crown
        m = glm::translate(b, { wx, 1.98f, 2.29f });
        m = glm::scale(m, { 0.34f, 0.22f, 0.04f });
        if (tWin > 0) drwTex(spV, spC, m, tWin, 7);
        else drw(spV, spC, m, skyBlueWin * 0.85f, 0, !g_day);
        // Shutters (wood, coral-tinted)
        m = glm::translate(b, { wx - sx * 0.25f, 1.60f, 2.27f });
        m = glm::rotate(m, glm::radians(-g_shutterSwing * 70.f), { 0, 1, 0 });
        m = glm::scale(m, { 0.14f, 0.55f, 0.04f });
        u("objectColor", coralTrim);
        drwTex(bxV, bxC, m, tWood, 8);
        m = glm::translate(b, { wx + sx * 0.25f, 1.60f, 2.27f });
        m = glm::rotate(m, glm::radians(g_shutterSwing * 70.f), { 0, 1, 0 });
        m = glm::scale(m, { 0.14f, 0.55f, 0.04f });
        drwTex(bxV, bxC, m, tWood, 8);
        u("objectColor", glm::vec3(1.f));
    }

    // ------------------------------------------------------------------ //
    // 9.  SECOND FLOOR WINDOWS  (3 arched, textured)
    // ------------------------------------------------------------------ //
    for (float wx : { -sx * 1.55f, 0.0f, sx * 1.55f }) {
        m = glm::translate(b, { wx, 3.55f, 2.47f });
        m = glm::scale(m, { 0.32f, 0.48f, 0.04f });
        if (tWin > 0) drwTex(bxV, bxC, m, tWin, 7);
        else drw(bxV, bxC, m, skyBlueWin, 0, !g_day);
        m = glm::translate(b, { wx, 4.05f, 2.47f });
        m = glm::scale(m, { 0.32f, 0.26f, 0.04f });
        if (tWin > 0) drwTex(spV, spC, m, tWin, 7);
        else drw(spV, spC, m, skyBlueWin * 0.80f, 0, !g_day);
        // Flower box ledge
        m = glm::translate(b, { wx, 3.25f, 2.52f });
        m = glm::scale(m, { 0.38f, 0.06f, 0.14f });
        drw(bxV, bxC, m, coralTrim, 0);
    }

    // ------------------------------------------------------------------ //
    // 10.  DECORATIVE DETAILS — flower boxes, lanterns, finial
    // ------------------------------------------------------------------ //
    // Flower boxes (terracotta + coloured blooms)
    for (float wx : { -sx * 1.35f, sx * 1.35f }) {
        m = glm::translate(b, { wx, 1.05f, 2.45f });
        m = glm::scale(m, { 0.36f, 0.10f, 0.16f });
        u("objectColor", glm::vec3(0.42f, 0.25f, 0.12f));
        drwTex(bxV, bxC, m, tStone, 8);
        u("objectColor", glm::vec3(1.f));
        for (int fi = 0; fi < 3; fi++) {
            glm::vec3 fc = (fi == 0) ? glm::vec3(1.0f, 0.30f, 0.50f)
                : (fi == 1) ? glm::vec3(1.0f, 0.85f, 0.15f)
                : glm::vec3(0.30f, 0.70f, 1.00f);
            m = glm::translate(b, { wx + sx * (fi - 1) * 0.11f, 1.22f, 2.48f });
            m = glm::scale(m, { 0.06f, 0.06f, 0.06f });
            drw(spV, spC, m, fc, 0, true);
        }
    }

    // Lantern posts
    for (float lx : { doorX - sx * 0.52f, doorX + sx * 0.52f }) {
        m = glm::translate(b, { lx, 1.15f, 2.35f });
        m = glm::scale(m, { 0.04f, 1.15f, 0.04f });
        u("objectColor", glm::vec3(0.25f, 0.22f, 0.18f));
        drwTex(cyV, cyC, m, tWood, 8);
        u("objectColor", glm::vec3(1.f));
        m = glm::translate(b, { lx, 2.35f, 2.35f });
        m = glm::scale(m, { 0.10f, 0.14f, 0.10f });
        drw(bxV, bxC, m, goldTrim, 0);
        glm::vec3 lGlow = g_day ? glm::vec3(0.9f, 0.7f, 0.3f) : glm::vec3(1.0f, 0.85f, 0.35f);
        m = glm::translate(b, { lx, 2.35f, 2.35f });
        m = glm::scale(m, { 0.08f, 0.10f, 0.08f });
        drw(spV, spC, m, lGlow, 0, !g_day);
    }

    // Gold star finial at roof peak
    for (int arm = 0; arm < 2; arm++) {
        m = glm::translate(b, { 0.0f, 7.72f, 0.0f });
        if (arm == 1) m = glm::rotate(m, glm::radians(90.f), { 0, 0, 1 });
        m = glm::scale(m, { 0.10f, 0.28f, 0.04f });
        drw(bxV, bxC, m, goldTrim, 0, true);
    }
}

// Simple half-timbered house used by the village scenes (unchanged)
static void drawHalfTimberHouse(glm::vec3 p, float facing, float sx = 1.f, bool flipDoor = false, glm::vec3 wallTint = { 1.f,1.f,1.f })
{
    glm::mat4 b = glm::translate(glm::mat4(1), p);
    b = glm::rotate(b, facing, { 0,1,0 });
    glm::mat4 m;
    // Stone Foundation
    m = glm::translate(b, { 0.0f, 0.2f, 0.0f });
    m = glm::scale(m, { sx * 2.4f, 0.2f, 2.0f });
    drwTex(bxV, bxC, m, texStone, 8);
    // Ground Floor Wall
    m = glm::translate(b, { 0.0f, 1.25f, 0.0f });
    m = glm::scale(m, { sx * 2.3f, 0.85f, 1.9f });
    u("objectColor", wallTint);
    drwTex(bxV, bxC, m, texWall, 8);
    u("objectColor", glm::vec3(1.f));
    // Lower plank band
    m = glm::translate(b, { 0.0f, 0.8f, 0.0f });
    m = glm::scale(m, { sx * 2.33f, 0.4f, 1.93f });
    drwTex(bxV, bxC, m, texPlanks, 8);
    // Vertical Beams ground floor
    for (float x : {-2.3f, -1.15f, 0.f, 1.15f, 2.3f}) {
        m = glm::translate(b, { x * sx, 1.25f, 1.93f });
        m = glm::scale(m, { 0.08f, 0.85f, 0.05f });
        drwTex(bxV, bxC, m, texWood, 8);
        m = glm::translate(b, { x * sx, 1.25f, -1.93f });
        m = glm::scale(m, { 0.08f, 0.85f, 0.05f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
    // Floor Divider Beam
    m = glm::translate(b, { 0.0f, 2.2f, 0.0f });
    m = glm::scale(m, { sx * 2.6f, 0.12f, 2.3f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Second Floor Wall
    m = glm::translate(b, { 0.0f, 3.4f, 0.0f });
    m = glm::scale(m, { sx * 2.5f, 1.08f, 2.2f });
    u("objectColor", wallTint * 0.95f);
    drwTex(bxV, bxC, m, texWall, 8);
    u("objectColor", glm::vec3(1.f));
    // SF horizontal beams
    for (float hy : {2.4f, 4.4f}) {
        m = glm::translate(b, { 0.0f, hy, 0.0f });
        m = glm::scale(m, { sx * 2.55f, 0.08f, 2.25f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
    // SF vertical beams
    for (float x : {-2.5f, -1.25f, 0.f, 1.25f, 2.5f}) {
        m = glm::translate(b, { x * sx, 3.4f, 2.22f });
        m = glm::scale(m, { 0.08f, 1.0f, 0.05f });
        drwTex(bxV, bxC, m, texWood, 8);
        m = glm::translate(b, { x * sx, 3.4f, -2.22f });
        m = glm::scale(m, { 0.08f, 1.0f, 0.05f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
    // SF diagonal X beams
    for (float rsx : {-1.0f, 1.0f}) {
        float cx = 1.875f * sx * rsx;
        for (float rz : {2.22f, -2.22f}) {
            m = glm::translate(b, { cx, 3.4f, rz });
            m = glm::rotate(m, glm::radians(rsx * 35.f), { 0,0,1 });
            m = glm::scale(m, { 0.06f, 1.2f, 0.05f });
            drwTex(bxV, bxC, m, texWood, 8);
            m = glm::translate(b, { cx, 3.4f, rz });
            m = glm::rotate(m, glm::radians(-rsx * 35.f), { 0,0,1 });
            m = glm::scale(m, { 0.06f, 1.2f, 0.05f });
            drwTex(bxV, bxC, m, texWood, 8);
        }
    }
    // Interior rooms
    m = glm::translate(b, { 0.0f, 1.10f, 0.0f });
    m = glm::scale(m, { sx * 2.05f, 0.78f, 1.62f });
    drw(bxV, bxC, m, { 0.80f, 0.72f, 0.58f });
    m = glm::translate(b, { 0.0f, 3.28f, 0.0f });
    m = glm::scale(m, { sx * 2.20f, 0.92f, 1.92f });
    drw(bxV, bxC, m, { 0.75f, 0.67f, 0.54f });
    m = glm::translate(b, { 0.0f, 2.22f, 0.0f });
    m = glm::scale(m, { sx * 2.15f, 0.07f, 1.78f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Roof
    m = glm::translate(b, { 0.0f, 4.45f, 0.0f });
    m = glm::scale(m, { sx * 2.7f, 1.8f, 2.45f });
    drwTex(rfV, rfC, m, texRoof, 8);
    // Chimney
    m = glm::translate(b, { sx * 1.5f, 6.2f, -0.8f });
    m = glm::scale(m, { 0.22f, 1.2f, 0.22f });
    drwTex(bxV, bxC, m, texStone, 8);
    m = glm::translate(b, { sx * 1.5f, 7.4f, -0.8f });
    m = glm::scale(m, { 0.26f, 0.12f, 0.26f });
    drwTex(bxV, bxC, m, texStone, 8);
    // Door
    float dx = flipDoor ? sx * 1.15f : -sx * 1.15f;
    for (int si = 0; si < 3; si++) {
        m = glm::translate(b, { dx, 0.08f + si * 0.13f, 1.96f + si * 0.18f });
        m = glm::scale(m, { 0.50f, 0.07f, 0.18f });
        drwTex(bxV, bxC, m, texStone, 8);
    }
    m = glm::translate(b, { dx, 0.95f, 1.93f });
    m = glm::scale(m, { 0.38f, 0.75f, 0.04f });
    drwTex(bxV, bxC, m, texWood, 7);
    m = glm::translate(b, { dx, 1.70f, 1.93f });
    m = glm::scale(m, { 0.38f, 0.28f, 0.04f });
    drwTex(spV, spC, m, texWindowArch, 7);
    // Windows SF
    for (float wx : {-0.6f * sx, 0.6f * sx}) {
        m = glm::translate(b, { wx, 3.4f, 2.22f });
        m = glm::scale(m, { 0.3f, 0.45f, 0.03f });
        drwTex(bxV, bxC, m, texWindows, 7);
        m = glm::translate(b, { wx, 3.85f, 2.22f });
        m = glm::scale(m, { 0.3f, 0.25f, 0.03f });
        drwTex(spV, spC, m, texWindowArch, 7);
    }
}

static void drawBarn(glm::vec3 p, float doorAngle)
{
    glm::mat4 m;

    // == 1. EXTERIOR WALLS (Medieval Plank/Timber style) ==
    // Back wall
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 3.2f, -5.5f));
    m = glm::scale(m, { 5.2f, 3.2f, 0.20f });
    drwTex(bxV, bxC, m, texBarnWall, 8);
    // Side walls
    for (int xi : {-1, 1}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(xi * 5.2f, 3.2f, 0));
        m = glm::scale(m, { 0.20f, 3.2f, 5.5f });
        drwTex(bxV, bxC, m, texBarnWall, 8);
    }
    // Front wall panels (sides of door opening)
    for (int xi : {-1, 1}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(xi * 4.4f, 3.2f, 5.5f));
        m = glm::scale(m, { 0.8f, 3.2f, 0.20f });
        drwTex(bxV, bxC, m, texBarnWall, 8);
    }
    // Front wall fill panels (between side panels and door) — fixes transparency
    // Left fill: from x=-3.6 to x=-1.5 (center=-2.55, half-width=1.05)
    m = glm::translate(glm::mat4(1), p + glm::vec3(-2.55f, 3.2f, 5.5f));
    m = glm::scale(m, { 1.05f, 3.2f, 0.20f });
    drwTex(bxV, bxC, m, texBarnWall, 8);
    // Right fill: from x=1.5 to x=3.6 (center=2.55, half-width=1.05)
    m = glm::translate(glm::mat4(1), p + glm::vec3(2.55f, 3.2f, 5.5f));
    m = glm::scale(m, { 1.05f, 3.2f, 0.20f });
    drwTex(bxV, bxC, m, texBarnWall, 8);
    // Front wall above door (from door top y=2.4 to wall top y=6.4)
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 4.5f, 5.5f));
    m = glm::scale(m, { 1.5f, 0.5f, 0.20f });
    drwTex(bxV, bxC, m, texBarnWall, 8);
    // Front wall upper part (above everything)
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 6.0f, 5.5f));
    m = glm::scale(m, { 3.6f, 0.4f, 0.20f });
    drwTex(bxV, bxC, m, texBarnWall, 8);

    // Horizontal timber beams on exterior (cross-beams)
    for (float wy : {1.5f, 3.5f, 5.8f}) {
        for (int xi : {-1, 1}) {
            m = glm::translate(glm::mat4(1), p + glm::vec3(xi * 5.22f, wy, 0));
            m = glm::scale(m, { 0.08f, 0.08f, 5.5f });
            drwTex(bxV, bxC, m, texWood, 8);
        }
    }
    // Vertical timber corner posts
    for (int xi : {-1, 1}) for (int zi : {-1, 1}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(xi * 5.15f, 3.2f, zi * 5.4f));
        m = glm::scale(m, { 0.12f, 3.2f, 0.12f });
        drwTex(bxV, bxC, m, texWood, 8);
    }

    // == 2. REALISTIC DOOR (properly sized) ==
    float doorW = 1.5f;  // Realistic single barn door width
    float doorH = 3.8f;  // Realistic door height
    // Door frame
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, doorH + 0.1f, 5.52f));
    m = glm::scale(m, { doorW + 0.15f, 0.12f, 0.06f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Hinged door panel
    glm::mat4 door = glm::translate(glm::mat4(1), p + glm::vec3(-doorW, doorH * 0.5f, 5.55f));
    door = glm::rotate(door, glm::radians(doorAngle), { 0, 1, 0 });
    door = glm::translate(door, { doorW, 0, 0 });
    glm::mat4 doorBase = glm::scale(door, { doorW, doorH * 0.5f, 0.08f });
    drwTex(bxV, bxC, doorBase, texBarnDoor, 1);
    // Door cross-brace (X pattern)
    for (float angle : {30.0f, -30.0f}) {
        glm::mat4 beam = glm::rotate(door, glm::radians(angle), { 0, 0, 1 });
        beam = glm::scale(beam, { 0.06f, doorH * 0.55f, 0.09f });
        drw(bxV, bxC, beam, { 0.25f, 0.15f, 0.07f });
    }
    // Door handle
    m = glm::translate(door, { doorW * 0.7f, 0, 0.09f });
    m = glm::scale(m, { 0.06f, 0.06f, 0.04f });
    drw(spV, spC, m, { 0.3f, 0.25f, 0.2f });

    // Window shutters (front wall, toy-house style — K toggles)
    {
        glm::vec3 wC = p + glm::vec3(-2.55f, 2.85f, 5.58f);
        float shAng = glm::radians(g_shutterSwing * 78.f);
        for (int s : {-1, 1}) {
            m = glm::translate(glm::mat4(1), wC + glm::vec3(s * 0.22f, 0, 0));
            m = glm::rotate(m, -s * shAng, { 0, 1, 0 });
            m = glm::translate(m, { s * 0.11f, 0, 0 });
            m = glm::scale(m, { 0.18f, 0.48f, 0.035f });
            drwTex(bxV, bxC, m, texWood, 8);
        }
    }

    // == 3. ROOF & RAFTERS ==
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 6.8f, 0));
    m = glm::scale(m, { 5.8f, 2.8f, 6.0f });
    drwTex(rfV, rfC, m, texRoof, 8);
    // Roof ridge beam
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 9.6f, 0));
    m = glm::scale(m, { 5.9f, 0.10f, 0.12f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Exposed Rafters
    for (float rz : {-4.5f, -2.0f, 0.f, 2.0f, 4.5f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.8f, rz));
        m = glm::scale(m, { 5.1f, 0.10f, 0.10f });
        drwTex(bxV, bxC, m, texBarnInner, 8);
        for (float rs : {-1.f, 1.f}) {
            glm::mat4 diag = glm::translate(glm::mat4(1), p + glm::vec3(rs * 2.5f, 6.5f, rz));
            diag = glm::rotate(diag, glm::radians(rs * 25.0f), { 0, 0, 1 });
            diag = glm::scale(diag, { 0.10f, 1.0f, 0.10f });
            drwTex(bxV, bxC, diag, texBarnInner, 8);
        }
    }

    // == 4. INTERIOR ==
    // Ground floor (textured planks)
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.02f, 0));
    m = glm::scale(m, { 5.0f, 0.02f, 5.3f });
    drwTex(bxV, bxC, m, texBarnFloor, 8);

    // Interior wall panels (inner face of exterior walls)
    // Back interior wall
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 3.0f, -5.3f));
    m = glm::scale(m, { 5.0f, 3.0f, 0.05f });
    drwTex(bxV, bxC, m, texBarnInner, 8);
    // Side interior walls
    for (int xi : {-1, 1}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(xi * 5.0f, 3.0f, 0));
        m = glm::scale(m, { 0.05f, 3.0f, 5.3f });
        drwTex(bxV, bxC, m, texBarnInner, 8);
    }

    // Loft Floor (half loft in the back)
    m = glm::translate(glm::mat4(1), p + glm::vec3(0.f, 3.4f, -2.8f));
    m = glm::scale(m, { 5.0f, 0.08f, 2.4f });
    drwTex(bxV, bxC, m, texBarnFloor, 8);
    // Loft railing
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 3.8f, -0.5f));
    m = glm::scale(m, { 5.0f, 0.06f, 0.06f });
    drwTex(bxV, bxC, m, texWood, 8);
    // Loft railing posts
    for (float rx : {-4.5f, -2.5f, 0.f, 2.5f, 4.5f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(rx, 3.65f, -0.5f));
        m = glm::scale(m, { 0.05f, 0.25f, 0.05f });
        drwTex(bxV, bxC, m, texWood, 8);
    }

    // Ladder to Loft
    for (float h : {0.f, 0.7f, 1.4f, 2.1f, 2.8f, 3.2f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(3.8f, h + 0.3f, -1.2f));
        m = glm::scale(m, { 0.35f, 0.03f, 0.03f });
        drw(bxV, bxC, m, { 0.32f, 0.22f, 0.12f });
    }
    for (float lx2 : {3.45f, 4.15f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(lx2, 1.7f, -1.2f));
        m = glm::scale(m, { 0.04f, 1.7f, 0.04f });
        drw(cyV, cyC, m, { 0.3f, 0.2f, 0.1f });
    }

    // == 5. PROPS & TOOLS (distinct natural colors) ==
    // Hay Bales — golden wheat color
    glm::vec3 hayCol = { 0.82f, 0.72f, 0.28f };
    for (int i = 0; i < 3; i++) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(-3.5f, 0.45f + i * 0.75f, -3.8f));
        m = glm::scale(m, { 0.75f, 0.42f, 0.75f });
        drw(bxV, bxC, m, hayCol);
    }
    // Loose hay near entrance — lighter straw
    m = glm::translate(glm::mat4(1), p + glm::vec3(3.5f, 0.35f, 3.0f));
    m = glm::scale(m, { 0.65f, 0.35f, 0.65f });
    drw(bxV, bxC, m, { 0.88f, 0.78f, 0.35f });

    // Crates on Loft — distinct reddish-brown
    glm::vec3 crateCol = { 0.52f, 0.32f, 0.14f };
    for (float cx : {-2.5f, -1.2f, 1.5f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(cx, 3.85f, -3.5f));
        m = glm::scale(m, { 0.4f, 0.4f, 0.4f });
        drw(bxV, bxC, m, crateCol);
        // Crate metal bands
        glm::mat4 band = glm::translate(glm::mat4(1), p + glm::vec3(cx, 3.85f, -3.09f));
        band = glm::scale(band, { 0.42f, 0.03f, 0.01f });
        drw(bxV, bxC, band, { 0.3f, 0.28f, 0.25f });
    }

    // Tool rack — dark iron color
    m = glm::translate(glm::mat4(1), p + glm::vec3(-4.9f, 2.0f, 2.0f));
    m = glm::scale(m, { 0.04f, 0.04f, 1.5f });
    drw(bxV, bxC, m, { 0.2f, 0.18f, 0.16f });
    // 3 hanging tools — different handle colors
    glm::vec3 toolCols[] = { { 0.45f,0.30f,0.15f }, { 0.35f,0.22f,0.12f }, { 0.50f,0.35f,0.18f } };
    for (int ti = 0; ti < 3; ti++) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(-4.85f, 1.4f, 1.2f + ti * 0.6f));
        m = glm::rotate(m, glm::radians(15.f), { 0, 0, 1 });
        m = glm::scale(m, { 0.03f, 0.55f, 0.03f });
        drw(cyV, cyC, m, toolCols[ti]);
        // Tool head (darker metal)
        glm::mat4 head = glm::translate(glm::mat4(1), p + glm::vec3(-4.82f, 1.8f, 1.2f + ti * 0.6f));
        head = glm::scale(head, { 0.06f, 0.06f, 0.02f });
        drw(bxV, bxC, head, { 0.25f, 0.22f, 0.20f });
    }

    // Barrel inside — uses existing drawBarrel
    drawBarrel(p + glm::vec3(-3.5f, 0, 2.5f));
    // Second barrel (different position)
    drawBarrel(p + glm::vec3(3.0f, 0, -3.0f));

    // Interior support pillars
    for (float xi : {-4.8f, 4.8f}) {
        for (float zi : {-4.0f, 3.0f}) {
            m = glm::translate(glm::mat4(1), p + glm::vec3(xi, 3.0f, zi));
            m = glm::scale(m, { 0.18f, 3.0f, 0.18f });
            drwTex(cyV, cyC, m, texWood, 1);
        }
    }

    // == 6. INTERIOR LANTERNS (Hanging Village-Style Lanterns) ==
    glm::vec3 lanternOff = { 0.0f, 0.0f, 0.0f };
    glm::vec3 lanternOn = { 1.0f, 0.95f, 0.65f };
    bool lanternActive = g_barnLanternsOn;  // Exclusively controlled by the state
    glm::vec3 lanternGlow = lanternActive ? lanternOn : lanternOff;

    // Two hanging lanterns inside
    for (float lz : {-2.0f, 2.5f}) {
        // Chain from ceiling
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.8f, lz));
        m = glm::scale(m, { 0.015f, 0.5f, 0.015f });
        drw(cyV, cyC, m, { 0.3f, 0.25f, 0.2f });

        // Lantern Cap
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.48f, lz));
        m = glm::scale(m, { 0.26f,0.08f,0.26f });
        drw(bxV, bxC, m, { 0.14f,0.13f,0.11f });

        // Lantern Base Box
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.15f, lz));
        m = glm::scale(m, { 0.24f,0.28f,0.24f });
        drw(bxV, bxC, m, { 0.14f,0.13f,0.11f });

        // Inner core
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.15f, lz));
        m = glm::scale(m, { 0.10f,0.14f,0.10f });
        drw(bxV, bxC, m, { 0.14f,0.13f,0.11f });

        // Glowing spherical bulb
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 5.15f, lz));
        m = glm::scale(m, { 0.38f,0.38f,0.38f });
        drw(spV, spC, m, lanternGlow, 0, lanternActive);

        // Reflection cone below
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 4.75f, lz));
        m = glm::scale(m, { 0.70f,0.55f,0.70f });
        drw(cnV, cnC, m, glm::vec3(1.f, 0.85f, 0.38f) * 0.055f, 0, lanternActive);
    }

    // Ceiling fan (toggle with G)
    if (g_ceilingFanOn) {
        glm::vec3 fc = p + glm::vec3(0.f, 5.72f, 0.f);
        m = glm::translate(glm::mat4(1), fc);
        m = glm::scale(m, { 0.08f, 0.12f, 0.08f });
        drw(cyV, cyC, m, { 0.35f, 0.32f, 0.30f });
        glm::mat4 spin = glm::translate(glm::mat4(1), fc);
        spin = glm::rotate(spin, g_fanBladeAngle, { 0, 1, 0 });
        for (int i = 0; i < 4; i++) {
            glm::mat4 blade = glm::rotate(spin, glm::radians((float)i * 90.f), { 0, 1, 0 });
            blade = glm::translate(blade, { 0.55f, 0, 0 });
            blade = glm::scale(blade, { 0.55f, 0.02f, 0.12f });
            drw(bxV, bxC, blade, { 0.55f, 0.52f, 0.48f });
        }
    }
}

// ?? Simple Wooden Cabin (Image 3 style) ??????????????????????????????????
static void drawWoodenCabin(glm::vec3 p, float facing, float sx = 1.f, glm::vec3 woodTint = { 1.f,1.f,1.f })
{
    glm::mat4 b = glm::translate(glm::mat4(1), p);
    b = glm::rotate(b, facing, { 0, 1, 0 });
    glm::mat4 m;

    // Stone foundation
    m = glm::translate(b, { 0.f, 0.18f, 0.f });
    m = glm::scale(m, { sx * 2.2f, 0.18f, 1.8f });
    drwTex(bxV, bxC, m, texStone, 8);

    // Main wooden walls (planks all around)
    m = glm::translate(b, { 0.f, 1.2f, 0.f });
    m = glm::scale(m, { sx * 2.1f, 1.0f, 1.7f });
    u("objectColor", woodTint);
    drwTex(bxV, bxC, m, texBarnWall, 8);
    u("objectColor", glm::vec3(1.f));

    // Corner posts (4 vertical beams)
    for (int xs : {-1, 1}) for (int zs : {-1, 1}) {
        m = glm::translate(b, { xs * sx * 2.05f, 1.2f, zs * 1.68f });
        m = glm::scale(m, { 0.09f, 1.0f, 0.09f });
        drwTex(bxV, bxC, m, texWood, 8);
    }

    // Top beam (horizontal around)
    m = glm::translate(b, { 0.f, 2.28f, 0.f });
    m = glm::scale(m, { sx * 2.2f, 0.09f, 1.82f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Bottom beam
    m = glm::translate(b, { 0.f, 0.38f, 0.f });
    m = glm::scale(m, { sx * 2.2f, 0.09f, 1.82f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Roof (simple, steep)
    m = glm::translate(b, { 0.f, 2.38f, 0.f });
    m = glm::scale(m, { sx * 2.4f, 1.5f, 2.0f });
    drwTex(rfV, rfC, m, texWood, 8);  // dark wood roof like image 3

    // Roof overhang beams (front & back)
    for (float rz : {-2.01f, 2.01f}) {
        for (float rx : {-sx * 1.8f, -sx * 0.6f, sx * 0.6f, sx * 1.8f}) {
            m = glm::translate(b, { rx, 2.8f, rz });
            m = glm::scale(m, { 0.07f, 0.6f, 0.07f });
            drwTex(bxV, bxC, m, texWood, 8);
        }
    }

    // Door (front, ground level)
    m = glm::translate(b, { -sx * 0.9f, 1.1f, 1.72f });
    m = glm::scale(m, { 0.35f, 0.72f, 0.04f });
    drwTex(bxV, bxC, m, texWood, 7);

    // Door frame
    m = glm::translate(b, { -sx * 0.9f, 1.83f, 1.72f });
    m = glm::scale(m, { 0.38f, 0.12f, 0.05f });
    drwTex(bxV, bxC, m, texWood, 8);

    // Small window
    m = glm::translate(b, { sx * 0.7f, 1.4f, 1.72f });
    m = glm::scale(m, { 0.28f, 0.28f, 0.04f });
    drwTex(bxV, bxC, m, texWindows, 7);

    // Steps (2 step staircase in front)
    for (int si = 0; si < 2; si++) {
        m = glm::translate(b, { -sx * 0.9f, 0.10f + si * 0.14f, 1.92f + si * 0.14f });
        m = glm::scale(m, { 0.38f, 0.07f, 0.14f });
        drwTex(bxV, bxC, m, texWood, 8);
    }
}

static void drawBridge(glm::vec3 p)
{
    // Bridge deck — Z ???? ????? (??? ??? ???? X ????)
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.32f, 0));
    m = glm::scale(m, { 9.0f, 0.22f, 3.2f }); // X ???? ????? = ??? ???
    drw(bxV, bxC, m, { 0.44f, 0.40f, 0.36f });

    // Railings (X ????)
    for (float zi : {-1.6f, 1.6f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.72f, zi));
        m = glm::scale(m, { 8.6f, 0.42f, 0.10f });
        drw(bxV, bxC, m, { 0.42f, 0.38f, 0.34f });
    }

    // Railing posts
    for (float xi : {-3.f, -1.f, 1.f, 3.f}) for (float zi : {-1.6f, 1.6f}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(xi, 0.60f, zi));
        m = glm::scale(m, { 0.14f, 0.60f, 0.14f });
        drw(bxV, bxC, m, { 0.40f, 0.36f, 0.32f });
    }

    // Stone arch pillars (???? ????? ?????????)
    for (float xi : {-2.8f, 0.f, 2.8f}) {
        for (float zi : {-1.1f, 1.1f}) {
            m = glm::translate(glm::mat4(1), p + glm::vec3(xi, -0.40f, zi));
            m = glm::scale(m, { 0.20f, 0.80f, 0.20f });
            drw(cyV, cyC, m, { 0.42f, 0.38f, 0.34f });
        }
        // Arch crossbar
        m = glm::translate(glm::mat4(1), p + glm::vec3(xi, 0.05f, 0));
        m = glm::scale(m, { 0.24f, 0.12f, 2.6f });
        drw(bxV, bxC, m, { 0.40f, 0.36f, 0.32f });
    }
}
static void drawCoastalTower(glm::vec3 p)
{
    float towerH = 12.0f;
    float towerW = 3.5f;

    // 1. Main Tower Body (Textured Stone)
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, towerH * 0.5f, 0));
    m = glm::scale(m, { towerW, towerH * 0.5f, towerW });
    drwTex(bxV, bxC, m, texCastle, 8); // Use castle brick texture

    // 2. Tower Base (Thicker foundation)
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.4f, 0));
    m = glm::scale(m, { towerW * 1.15f, 0.4f, towerW * 1.15f });
    drwTex(bxV, bxC, m, texCastle, 8);

    // 3. Battlements (Top rim)
    float rimH = towerH + 0.5f;
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, rimH, 0));
    m = glm::scale(m, { towerW * 1.1f, 0.5f, towerW * 1.1f });
    drwTex(bxV, bxC, m, texCastle, 8);

    // Crenellations (Teeth of the battlements)
    int numTeeth = 5;
    for (int side = 0; side < 4; side++) {
        float angle = side * PI / 2.f;
        float cx = cosf(angle) * (towerW * 0.95f);
        float cz = sinf(angle) * (towerW * 0.95f);
        float dx = -sinf(angle) * (towerW * 1.8f) / (numTeeth - 1);
        float dz = cosf(angle) * (towerW * 1.8f) / (numTeeth - 1);

        for (int i = 0; i < numTeeth; i++) {
            // Skip corners to avoid overlapping
            if (i == 0 || i == numTeeth - 1) continue;
            float px = cx + dx * (i - (numTeeth - 1) * 0.5f);
            float pz = cz + dz * (i - (numTeeth - 1) * 0.5f);
            m = glm::translate(glm::mat4(1), p + glm::vec3(px, rimH + 0.8f, pz));
            m = glm::scale(m, { 0.35f, 0.4f, 0.35f });
            drwTex(bxV, bxC, m, texCastle, 8);
        }
    }
    // Corner crenellations
    for (int cx : {-1, 1}) for (int cz : {-1, 1}) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(cx * towerW * 0.95f, rimH + 0.8f, cz * towerW * 0.95f));
        m = glm::scale(m, { 0.45f, 0.4f, 0.45f });
        drwTex(bxV, bxC, m, texCastle, 8);
    }

    // 4. Wooden Entrance Door
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 1.4f, towerW + 0.05f));
    m = glm::scale(m, { 0.8f, 1.4f, 0.1f });
    drwTex(bxV, bxC, m, texWood, 8); // Wooden door
    // Door arch
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 2.8f, towerW + 0.05f));
    m = glm::scale(m, { 0.8f, 0.3f, 0.1f });
    drwTex(cyV, cyC, m, texCastle, 8); // Stone arch over door

    // 5. Windows
    glm::vec3 winCol = g_day ? glm::vec3(0.1f, 0.2f, 0.3f) : glm::vec3(1.0f, 0.8f, 0.3f);
    bool emit = !g_day;
    for (float wy : { 5.0f, 8.0f }) {
        // Front & Back windows
        for (float wz : {-towerW - 0.02f, towerW + 0.02f}) {
            m = glm::translate(glm::mat4(1), p + glm::vec3(0, wy, wz));
            m = glm::scale(m, { 0.25f, 0.6f, 0.05f });
            drw(bxV, bxC, m, winCol, 0, emit);
            // Window sill/frame
            m = glm::translate(glm::mat4(1), p + glm::vec3(0, wy - 0.6f, wz));
            m = glm::scale(m, { 0.35f, 0.05f, 0.1f });
            drw(bxV, bxC, m, { 0.3f, 0.3f, 0.3f });
        }
        // Left & Right windows
        for (float wx : {-towerW - 0.02f, towerW + 0.02f}) {
            m = glm::translate(glm::mat4(1), p + glm::vec3(wx, wy, 0));
            m = glm::scale(m, { 0.05f, 0.6f, 0.25f });
            drw(bxV, bxC, m, winCol, 0, emit);
            m = glm::translate(glm::mat4(1), p + glm::vec3(wx, wy - 0.6f, 0));
            m = glm::scale(m, { 0.1f, 0.05f, 0.35f });
            drw(bxV, bxC, m, { 0.3f, 0.3f, 0.3f });
        }
    }

    // 6. Flag pole & Flag on top
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, towerH + 2.5f, 0));
    m = glm::scale(m, { 0.04f, 2.5f, 0.04f });
    drw(cyV, cyC, m, { 0.2f, 0.2f, 0.2f }); // metal pole

    // Waving flag
    float t = (float)glfwGetTime() * 1.5f;
    for (int i = 0; i < 6; i++) {
        float wave = sinf(t - i * 0.5f) * 0.15f;
        m = glm::translate(glm::mat4(1), p + glm::vec3(0.2f + i * 0.2f, towerH + 4.5f, wave));
        m = glm::scale(m, { 0.12f, 0.4f, 0.02f });
        drw(bxV, bxC, m, { 0.8f, 0.1f, 0.15f }); // Red flag
    }
}
static void drawPillar(glm::vec3 p, float h, bool broken = false)
{
    float ph = broken ? h * 0.6f : h;
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, ph, 0));
    m = glm::scale(m, { 0.4f,ph,0.4f });
    drw(cyV, cyC, m, { 0.44f,0.41f,0.38f });
    if (!broken) {
        m = glm::translate(glm::mat4(1), p + glm::vec3(0, h * 2.05f, 0));
        m = glm::scale(m, { 0.52f,0.12f,0.52f });
        drw(bxV, bxC, m, { 0.42f,0.38f,0.35f });
    }
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.12f, 0));
    m = glm::scale(m, { 0.52f,0.12f,0.52f });
    drw(bxV, bxC, m, { 0.42f,0.38f,0.35f });
}
static void drawWallSegment(glm::vec3 p, float len, float rot = 0.f)
{
    glm::mat4 m = glm::translate(glm::mat4(1), p + glm::vec3(0, 0.6f, 0));
    m = glm::rotate(m, rot, { 0,1,0 });
    m = glm::scale(m, { len,0.60f,0.28f });
    drw(bxV, bxC, m, { 0.44f,0.41f,0.37f });
    m = glm::translate(glm::mat4(1), p + glm::vec3(0, 1.1f, 0));
    m = glm::rotate(m, rot, { 0,1,0 });
    m = glm::scale(m, { len * 0.9f,0.15f,0.30f });
    drw(bxV, bxC, m, { 0.42f,0.38f,0.34f });
}
static void drawFence(glm::vec3 p, float angle, float totalLen)
{
    glm::mat4 b = glm::translate(glm::mat4(1), p);
    b = glm::rotate(b, angle, { 0, 1, 0 });
    int posts = (int)(totalLen / 1.8f) + 1;
    if (posts < 2) posts = 2;
    float step = totalLen / (posts - 1);
    glm::vec3 woodCol = { 0.32f, 0.25f, 0.18f };
    for (int i = 0; i < posts; i++) {
        float x = -totalLen * 0.5f + i * step;
        glm::mat4 m = glm::translate(b, { x, 0.45f, 0.f });
        m = glm::scale(m, { 0.08f, 0.45f, 0.08f });
        drw(cyV, cyC, m, woodCol);
        if (i < posts - 1) {
            float rx = x + step * 0.5f;
            for (float ry : {0.35f, 0.65f}) {
                glm::mat4 r = glm::translate(b, { rx, ry, 0.f });
                r = glm::scale(r, { step * 0.5f, 0.035f, 0.035f });
                drw(bxV, bxC, r, woodCol * 0.85f);
            }
        }
    }
}

static void drawStonePath(glm::vec3 from, glm::vec3 to, float width = 1.0f)
{
    glm::vec3 mid = (from + to) * 0.5f;
    float len = glm::length(to - from);
    float angle = atan2f(to.x - from.x, to.z - from.z);

    glm::mat4 m = glm::translate(glm::mat4(1), { mid.x, 0.015f, mid.z });
    m = glm::rotate(m, angle, { 0, 1, 0 });
    m = glm::scale(m, { width * 0.5f, 0.012f, len * 0.5f });
    // Prefer image-textured road; fallback to procedural cobblestone.
    if (texStone > 0) drwTex(bxV, bxC, m, texStone, 8);
    else drw(bxV, bxC, m, {}, 2);

    // Darker center strip to strengthen road readability.
    glm::mat4 r = glm::translate(glm::mat4(1), { mid.x, 0.020f, mid.z });
    r = glm::rotate(r, angle, { 0, 1, 0 });
    r = glm::scale(r, { width * 0.20f, 0.006f, len * 0.49f });
    drw(bxV, bxC, r, { 0.23f, 0.20f, 0.16f }, 4);
}

// ---------------------------------------------------------------------------
// Smooth Bézier path — draws a textured road strip along a cubic Bézier curve.
// p0/p3 = endpoints, p1/p2 = control points, width = half-width of each slab.
// ---------------------------------------------------------------------------
static void drawBezierPath(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3,
    float width = 1.5f, int segments = 24)
{
    auto bezier = [&](float t) -> glm::vec3 {
        float u = 1.f - t;
        return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3;
        };

    GLuint roadTex = (texPath > 0) ? texPath : (texStone > 0 ? texStone : 0);

    for (int i = 0; i < segments; i++) {
        float t0 = (float)i / segments;
        float t1 = (float)(i + 1) / segments;

        glm::vec3 a = bezier(t0);
        glm::vec3 b = bezier(t1);
        glm::vec3 mid = (a + b) * 0.5f;
        float len = glm::length(b - a);
        if (len < 1e-4f) continue;

        // Orient slab along the segment direction
        float angle = atan2f(b.x - a.x, b.z - a.z);

        // Main road slab
        glm::mat4 m = glm::translate(glm::mat4(1), { mid.x, 0.016f, mid.z });
        m = glm::rotate(m, angle, { 0, 1, 0 });
        m = glm::scale(m, { width, 0.014f, len * 0.52f });
        if (roadTex > 0) drwTex(bxV, bxC, m, roadTex, 8);
        else             drw(bxV, bxC, m, { 0.52f, 0.48f, 0.42f }, 2);

        // Subtle centre-line highlight
        glm::mat4 cl = glm::translate(glm::mat4(1), { mid.x, 0.022f, mid.z });
        cl = glm::rotate(cl, angle, { 0, 1, 0 });
        cl = glm::scale(cl, { width * 0.18f, 0.006f, len * 0.51f });
        drw(bxV, bxC, cl, { 0.30f, 0.27f, 0.22f }, 0);
    }
}

// =============================================================================
// ?? Castle ????????????????????????????????????????????????????????????????????
// =============================================================================
static void drawCastle(glm::vec3 pos)
{
    glm::mat4 b = glm::translate(glm::mat4(1), pos);
    glm::mat4 m;

    // ?? Color fallback (used when no texture) ?????????????????????????????
    glm::vec3 stoneCol = { 0.50f, 0.46f, 0.40f };
    glm::vec3 roofCol = { 0.20f, 0.28f, 0.18f }; // dark slate green
    glm::vec3 gateCol = { 0.22f, 0.18f, 0.12f };

    // ?? Half-sizes of the courtyard ????????????????????????????????????????
    // Outer keep: 14 wide x 14 deep.  Towers at each corner, radius 1.8
    const float TW = 7.0f;   // half-width of keep
    const float TH = 12.0f;  // tower height half (cylinder goes +-TH)
    const float TR = 1.8f;   // tower radius
    const float WH = 8.0f;   // curtain-wall half-height
    const float WT = 0.7f;   // curtain-wall half-thickness

    // ??????????????????????????????????????????????????????????????????????
    // 1. FOUR CORNER TOWERS (cylinders)
    // ??????????????????????????????????????????????????????????????????????
    for (int xs : {-1, 1})
        for (int zs : {-1, 1})
        {
            // Tower shaft
            m = glm::translate(b, { xs * TW, TH, zs * TW });
            m = glm::scale(m, { TR, TH, TR });
            drwTex(cyV, cyC, m, texCastle, 8); // Changed from 0 to 8 to enable triplanar texture

            // Battlements ring on top of each tower
            for (int k = 0; k < 8; k++)
            {
                float ang = k * (PI / 4.f);
                float bx2 = cosf(ang) * (TR * 0.85f);
                float bz2 = sinf(ang) * (TR * 0.85f);
                m = glm::translate(b, { xs * TW + bx2, TH * 2.f + 0.6f, zs * TW + bz2 });
                m = glm::scale(m, { 0.28f, 0.55f, 0.28f });
                drwTex(bxV, bxC, m, texCastle, 8); // Changed from 0 to 8
            }

            // Cone roof on each tower
            m = glm::translate(b, { xs * TW, TH * 2.f + 0.4f, zs * TW });
            m = glm::scale(m, { TR * 1.25f, TR * 2.5f, TR * 1.25f });
            drw(cnV, cnC, m, roofCol);
        }

    // ??????????????????????????????????????????????????????????????????????
    // 2. CURTAIN WALLS (boxes connecting the towers)
    // ??????????????????????????????????????????????????????????????????????
    // Front wall  (+Z side)  — has the gate gap
    //   Left half
    m = glm::translate(b, { -(TW * 0.5f + TR * 0.5f), WH, TW });
    m = glm::scale(m, { TW * 0.5f - TR - 1.5f, WH, WT });
    drwTex(bxV, bxC, m, texCastle, 8);
    //   Right half
    m = glm::translate(b, { (TW * 0.5f + TR * 0.5f), WH, TW });
    m = glm::scale(m, { TW * 0.5f - TR - 1.5f, WH, WT });
    drwTex(bxV, bxC, m, texCastle, 8);

    // Back wall   (-Z side)
    m = glm::translate(b, { 0.f, WH, -TW });
    m = glm::scale(m, { TW - TR, WH, WT });
    drwTex(bxV, bxC, m, texCastle, 8);

    // Left wall   (-X side)
    m = glm::translate(b, { -TW, WH, 0.f });
    m = glm::scale(m, { WT, WH, TW - TR });
    drwTex(bxV, bxC, m, texCastle, 8);

    // Right wall  (+X side)
    m = glm::translate(b, { TW, WH, 0.f });
    m = glm::scale(m, { WT, WH, TW - TR });
    drwTex(bxV, bxC, m, texCastle, 8);

    // ??????????????????????????????????????????????????????????????????????
    // 3. WALL CRENELLATIONS (merlons along the top of each curtain wall)
    // ??????????????????????????????????????????????????????????????????????
    // Front wall merlons (left & right halves, skip gate area)
    for (int s : {-1, 1})
        for (int k = 0; k < 4; k++)
        {
            float wx = s * (TR + 1.6f + k * 1.4f);
            m = glm::translate(b, { wx, WH * 2.f + 0.45f, TW });
            m = glm::scale(m, { 0.35f, 0.45f, 0.35f });
            drwTex(bxV, bxC, m, texCastle, 8);
        }
    // Back wall merlons
    for (int k = -3; k <= 3; k++)
    {
        m = glm::translate(b, { k * 1.6f, WH * 2.f + 0.45f, -TW });
        m = glm::scale(m, { 0.35f, 0.45f, 0.35f });
        drwTex(bxV, bxC, m, texCastle, 8);
    }
    // Side wall merlons
    for (int sx : {-1, 1})
        for (int k = -3; k <= 3; k++)
        {
            m = glm::translate(b, { (float)sx * TW, WH * 2.f + 0.45f, k * 1.6f });
            m = glm::scale(m, { 0.35f, 0.45f, 0.35f });
            drwTex(bxV, bxC, m, texCastle, 8);
        }

    // ??????????????????????????????????????????????????????????????????????
    // 4. GATEHOUSE (front centre, flanking the opening)
    // ??????????????????????????????????????????????????????????????????????
    // Gate side pillars
    for (int xs : {-1, 1})
    {
        m = glm::translate(b, { xs * 1.5f, WH * 0.7f, TW });
        m = glm::scale(m, { 0.55f, WH * 0.7f, WT * 1.8f });
        drwTex(bxV, bxC, m, texCastle, 8);
    }
    // Gate lintel (crossbar above the arch)
    m = glm::translate(b, { 0.f, WH * 1.35f, TW });
    m = glm::scale(m, { 1.6f, 0.35f, WT * 1.8f });
    drwTex(bxV, bxC, m, texCastle, 8);
    // Gate archway (dark wood door)
    m = glm::translate(b, { 0.f, WH * 0.52f, TW + WT * 0.5f });
    m = glm::scale(m, { 1.05f, WH * 0.52f, 0.12f });
    drw(bxV, bxC, m, gateCol);
    // Portcullis bars (vertical)
    for (int k = -1; k <= 1; k++)
    {
        m = glm::translate(b, { k * 0.36f, WH * 0.52f, TW + WT * 0.5f + 0.05f });
        m = glm::scale(m, { 0.06f, WH * 0.52f, 0.06f });
        drw(bxV, bxC, m, { 0.25f, 0.22f, 0.18f });
    }

    // ??????????????????????????????????????????????????????????????????????
    // 5. INNER KEEP (central tall tower)
    // ??????????????????????????????????????????????????????????????????????
    const float KH = 16.f; // keep half-height
    const float KW = 2.8f; // keep half-width
    m = glm::translate(b, { 0.f, KH, 0.f });
    m = glm::scale(m, { KW, KH, KW });
    drwTex(bxV, bxC, m, texCastle, 8);

    // Keep battlements
    for (int xs : {-1, 0, 1})
        for (int zs : {-1, 0, 1})
        {
            if (xs == 0 && zs == 0) continue;
            m = glm::translate(b, { xs * (KW - 0.4f), KH * 2.f + 0.5f, zs * (KW - 0.4f) });
            m = glm::scale(m, { 0.38f, 0.55f, 0.38f });
            drwTex(bxV, bxC, m, texCastle, 8);
        }

    // Keep cone roof
    m = glm::translate(b, { 0.f, KH * 2.f + 0.3f, 0.f });
    m = glm::scale(m, { KW * 1.3f, KW * 3.5f, KW * 1.3f });
    drw(cnV, cnC, m, roofCol);

    // Keep windows (glowing)
    glm::vec3 wc = g_day ? glm::vec3(0.65f, 0.75f, 0.95f)
        : glm::vec3(1.0f, 0.85f, 0.30f);
    for (float wy : { 6.f, 14.f, 22.f })
        for (int xs : {-1, 1})
        {
            m = glm::translate(b, { xs * (KW + 0.01f), wy, 0.f });
            m = glm::scale(m, { 0.04f, 0.50f, 0.18f });
            drw(bxV, bxC, m, wc, 0, !g_day);
        }

    // ??????????????????????????????????????????????????????????????????????
    // 6. COURTYARD GROUND
    // ??????????????????????????????????????????????????????????????????????
    m = glm::translate(b, { 0.f, 0.02f, 0.f });
    m = glm::scale(m, { TW - TR, 0.02f, TW - TR });
    drwTex(bxV, bxC, m, texCastle, 8);
}

// =============================================================================
// ?? Rain ??????????????????????????????????????????????????????????????????????
// =============================================================================
static const int N_DROPS = 750;
struct Drop { float dx, dz, y, spd; };
static Drop   g_drops[N_DROPS];
static GLuint g_rainVAO, g_rainVBO;

static void initRain()
{
    srand(2024);
    for (auto& d : g_drops) {
        d.dx = ((rand() % 560) - 280) / 10.f;
        d.dz = ((rand() % 560) - 280) / 10.f;
        d.y = ((rand() % 230)) / 10.f;
        d.spd = 8.f + (rand() % 80) / 10.f;
    }
    glGenVertexArrays(1, &g_rainVAO);
    glGenBuffers(1, &g_rainVBO);
    glBindVertexArray(g_rainVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_rainVBO);
    // ? 2 vertices per drop, each vertex = pos(3) + normal(3) = 6 floats
    glBufferData(GL_ARRAY_BUFFER, N_DROPS * 2 * 6 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}
static void updateRain(float dt)
{
    for (auto& d : g_drops) {
        d.y -= d.spd * dt;
        if (d.y < -0.4f) {
            d.y = 18.f + (rand() % 50) / 10.f;
            d.dx = ((rand() % 560) - 280) / 10.f;
            d.dz = ((rand() % 560) - 280) / 10.f;
        }
    }
    static std::vector<float> rv;
    rv.clear(); rv.reserve(N_DROPS * 12);
    float nx[3] = { 0,1,0 };
    for (auto& d : g_drops) {
        float wx = cam.pos.x + d.dx, wz = cam.pos.z + d.dz;
        rv.push_back(wx);       rv.push_back(d.y + 0.28f); rv.push_back(wz);
        rv.push_back(nx[0]); rv.push_back(nx[1]); rv.push_back(nx[2]);
        rv.push_back(wx + 0.05f); rv.push_back(d.y);       rv.push_back(wz);
        rv.push_back(nx[0]); rv.push_back(nx[1]); rv.push_back(nx[2]);
    }
    glBindBuffer(GL_ARRAY_BUFFER, g_rainVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, rv.size() * sizeof(float), rv.data());
}
static void drawRainParticles()
{
    if (!g_rain) return;
    // ? Restore view/projection before drawing rain (compass block changes them)
    int fbW, fbH;
    glfwGetFramebufferSize(glfwGetCurrentContext(), &fbW, &fbH);
    extern Camera cam;
    glm::mat4 view = cam.view();
    glm::mat4 proj = glm::perspective(glm::radians(cam.fov), (float)fbW / (float)fbH, 0.05f, 280.f);
    u("projection", proj);
    u("view", view);
    glEnable(GL_DEPTH_TEST);

    u("matType", 0); u("isEmissive", 1);
    u("objectColor", glm::vec3(0.60f, 0.72f, 0.88f));
    u("model", glm::mat4(1));
    glBindVertexArray(g_rainVAO);
    glDrawArrays(GL_LINES, 0, N_DROPS * 2);
}

// =============================================================================
// ?? Road helper ???????????????????????????????????????????????????????????????
// Draws a single cobblestone road segment between two world-space points
// =============================================================================
static void drawRoadSegment(glm::vec3 from, glm::vec3 to, float width = 3.0f)
{
    glm::vec3 mid = (from + to) * 0.5f;
    float len = glm::length(to - from);
    float angle = atan2f(to.x - from.x, to.z - from.z);

    glm::mat4 m = glm::translate(glm::mat4(1), { mid.x, 0.014f, mid.z });
    m = glm::rotate(m, angle, { 0, 1, 0 });
    m = glm::scale(m, { width, 0.018f, len * 0.5f });
    drw(bxV, bxC, m, {}, 2);
}
// =============================================================================
// ?? Scenes – each now takes a glm::vec3 offset ????????????????????????????????
// =============================================================================

static void drawSkyDome()
{
    glDepthMask(GL_FALSE);
    u("isBackground", 1);

    // Use a huge sphere around the camera, negative X scale flips UVs and winding order
    // Because we specifically mapped vv=0.0 starting near the equator, we don't need to lift the dome up anymore.
    // We can center it directly at cam.pos (so equator meshes with the horizon)
    glm::mat4 m = glm::translate(glm::mat4(1), cam.pos + glm::vec3(0, -5.f, 0));
    m = glm::scale(m, { -240.f, 200.f, 240.f });
    u("model", m);

    // Smooth blending color with day/night and rain states
    glm::vec3 baseCol = g_day ? glm::vec3(1.0f) : glm::vec3(0.08f, 0.10f, 0.20f);
    if (g_rain) baseCol *= 0.45f;

    u("objectColor", baseCol);
    u("matType", 7); // Using basic texture matType
    u("isEmissive", 1); // Rendering self-illuminated to not have awkward normals

    if (texHorizon > 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texHorizon);
        u("tex0", 0);
    }

    glBindVertexArray(sdV);
    glDrawArrays(GL_TRIANGLES, 0, sdC);

    u("isBackground", 0);
    glDepthMask(GL_TRUE);
}

static void drawRoadEntrance()
{
    drawPillar({ -2.0f,0,7.f }, 2.2f, false);
    drawPillar({ 2.0f,0,7.f }, 2.2f, false);
    glm::mat4 m = glm::translate(glm::mat4(1), { 0,5.0f,7.f });
    m = glm::scale(m, { 2.5f,0.18f,0.25f });
    drw(bxV, bxC, m, { 0.44f,0.40f,0.36f });
    drawTree({ -4.f,0,6.5f }, 1.0f, 90);
    drawTree({ 4.f,0,6.5f }, 1.0f, 91);
    drawTree({ -5.5f,0,4.f }, 1.1f, 92);
    drawTree({ 5.5f,0,4.f }, 1.1f, 93);
}

static void drawRoadEnd(glm::vec3 off)
{
    float z = -205.f + off.z;
    drawWallSegment({ -5.f + off.x,0,z }, 4.0f, 0.0f);
    drawWallSegment({ 5.f + off.x,0,z }, 4.0f, 0.0f);
    drawPillar({ -9.f + off.x,0,z }, 2.0f, true);
    drawPillar({ 9.f + off.x,0,z }, 2.0f, true);
    for (int i = 0; i < 5; i++) {
        drawTree({ -6.f - i * 2.2f + off.x,0,z - 1.f + i * 0.5f }, 1.1f + i * 0.06f, 95 + i);
        drawTree({ 6.f + i * 2.2f + off.x,0,z - 1.f + i * 0.5f }, 1.1f + i * 0.06f, 100 + i);
    }
    for (int i = 0; i < 8; i++)
        drawTree({ -14.f + i * 4.f + off.x,0,z - 4.f }, 1.3f + i * 0.04f, 105 + i);
}

static void drawSceneForestEntrance(glm::vec3 off)
{
    float fx = off.x, fz = off.z;

    // ?? 1. Entrances & Ruins ??
    drawPillar({ -3.5f + fx, 0, 1.f + fz }, 2.5f, false);
    drawPillar({ 3.5f + fx, 0, 1.f + fz }, 2.5f, false);
    drawWallSegment({ -6.f + fx, 0, -3.f + fz }, 3.0f, 0.22f);
    drawWallSegment({ 5.5f + fx, 0, -5.f + fz }, 2.5f, -0.15f);
    drawPillar({ -8.f + fx, 0, -4.f + fz }, 2.0f, true);
    drawPillar({ 7.5f + fx, 0, -6.f + fz }, 2.2f, true);
    drawPillar({ -5.f + fx, 0, -10.f + fz }, 1.8f, true);

    // ?? 2. Mushroom Park ??
    // Stone path into the forest park
    drawStonePath({ fx, 0, 1.f + fz }, { fx - 4.f, 0, -8.f + fz }, 1.5f);

    // Benches (Stumps)
    drawStump({ fx - 6.f, 0, -8.f + fz }, 0.45f, 0.48f);
    drawStump({ fx - 3.5f, 0, -10.5f + fz }, 0.38f, 0.42f);

    // Fairy Ring of mushrooms
    for (int i = 0; i < 10; i++) {
        float a = i * (PI * 2.f / 10.f);
        float r = 2.2f;
        glm::vec3 mPos = { fx - 5.f + cosf(a) * r, 0.f, -12.f + fz + sinf(a) * r };
        drawMushroom(mPos, 0.72f, (i % 2 == 0) ? glm::vec3(1, 0.2, 0.2) : glm::vec3(0.2, 0.6, 1));
    }

    // Dense scattered mushrooms
    for (int i = 0; i < 15; i++) {
        // Use a simple deterministic "hash" for scattering
        float mx = glm::fract(sin(float(i) * 12.9898f) * 43758.5453f) * 12.f - 6.f;
        float mz = glm::fract(sin(float(i) * 78.233f) * 43758.5453f) * 12.f - 12.f;

        // ??????? ???? ???? ?????? ??? ?? ??? (x axis is road)
        if (abs(mx) < 4.0f) continue;

        drawMushroom({ fx + mx, 0.f, fz + mz }, 0.65f, { 0.4f, 0.1f, 0.9f });
    }

    // ?? 3. Trees (Groves) ??
    for (int i = 0; i < 6; i++) {
        drawTree({ -5.f - i * 1.8f + fx, 0.f, -3.f - i * 2.2f + fz }, 1.2f + i * 0.05f, i + 20);
        drawTree({ 5.f + i * 1.8f + fx, 0.f, -3.f - i * 2.2f + fz }, 1.2f + i * 0.05f, i + 30);
    }
}


// Fractal Fern: recursive branching decorative plant
// Fractal Fern: Realistic Pinnate Frond structure in C++
static void drawFractalFern(glm::vec3 p, glm::vec3 dir, float len, int depth)
{
    if (depth <= 0 || len < 0.02f) return;
    float t = (float)glfwGetTime();

    // 1. Organic curvature and swaying
    // Natural ferns curve gracefully towards their tips
    float curveAmt = 0.14f * (1.1f - (float)depth / 5.0f);
    glm::vec3 up = { 0.0f, 1.0f, 0.0f };
    glm::vec3 side = glm::normalize(glm::cross(dir, up + glm::vec3(0.01f, 0.0f, 0.0f)));

    // Wind Sway (Differentiated frequency for organic feel)
    float sway = sinf(t * 1.25f + p.x * 0.45f + p.z * 0.35f) * 0.055f;
    glm::vec3 rachisDir = glm::normalize(dir + side * (curveAmt + sway));
    glm::vec3 end = p + rachisDir * len;

    // 2. Draw Rachis (Main Stem segment)
    float thick = 0.026f * ((float)depth / 5.0f + 0.18f);
    glm::mat4 m = glm::translate(glm::mat4(1), (p + end) * 0.5f);

    // Orient the cylinder (default along Y) to align with rachisDir
    glm::vec3 axis = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), rachisDir);
    float angle = acosf(glm::clamp(glm::dot(glm::vec3(0.0f, 1.0f, 0.0f), rachisDir), -1.0f, 1.0f));
    if (glm::length(axis) > 0.001f) {
        m = glm::rotate(m, angle, glm::normalize(axis));
    }
    m = glm::scale(m, { thick, len * 0.51f, thick });
    drw(cyV, cyC, m, { 0.11f, 0.41f, 0.06f });

    // 3. Pinnate Branching: Multiple side-leaflets (Pinnae) along the stem
    // This creates the distinctive 'fern frond' appearance instead of simple V-branches
    int pairs = (depth > 1) ? 3 : 1;
    for (int i = 1; i <= pairs; i++) {
        float f = (float)i / (pairs + 1); // f in [0,1] along this segment
        glm::vec3 leafP = p + rachisDir * (len * f);
        float leafLen = len * 0.75f * (1.05f - f * 0.45f); // Tapering leaf size

        for (int s : {-1, 1}) {
            // Leaflets point out from sides and slightly angled up towards the tip
            glm::vec3 lDir = glm::normalize(side * (float)s + rachisDir * 0.22f);
            glm::mat4 lm = glm::translate(glm::mat4(1), leafP + lDir * (leafLen * 0.48f));

            // Align leaf quad (textured with farn.png)
            glm::vec3 lSide = glm::normalize(glm::cross(lDir, up));
            glm::vec3 lUp = glm::cross(lSide, lDir);

            glm::mat4 lRot = glm::mat4(1.0f);
            lRot[0] = glm::vec4(lSide, 0.0f);
            lRot[1] = glm::vec4(lDir, 0.0f);
            lRot[2] = glm::vec4(lUp, 0.0f);

            lm = lm * lRot;
            lm = glm::scale(lm, { leafLen * 0.38f, leafLen * 0.52f, 0.01f });
            drwTex(bxV, bxC, lm, texFern, 1);
        }
    }

    // 4. Recursive Tail (next part of the Frond)
    drawFractalFern(end, rachisDir, len * 0.81f, depth - 1);
}

static void drawSceneCampsite(float t, glm::vec3 off)
{
    float z = -37.f + off.z;
    // === All campsite elements placed to the LEFT side of the road ===
    // Fire, tent, bench, stumps, barrels — all shifted left (negative X)
    float lx = off.x - 8.0f; // Left offset from road center

    drawFire(glm::vec3(lx - 2.8f, 0.f, z) + glm::vec3(0, 0, 0), t);
    drawStump({ lx - 4.2f, 0.f, z + 1.5f }, 0.30f, 0.32f);
    drawStump({ lx - 2.5f, 0.f, z + 2.2f }, 0.25f, 0.26f);
    drawStump({ lx - 1.8f, 0.f, z + 0.0f }, 0.28f, 0.30f);
    drawStump({ lx + 0.0f, 0.f, z - 1.0f }, 0.22f, 0.23f);
    drawTent({ lx - 5.8f, 0.f, z + 3.0f }, glm::radians(90.0f));
    drawBench({ lx + 1.5f, 0.f, z + 1.5f }, 0.85f);
    drawBarrel({ lx - 0.8f, 0.f, z - 2.5f });
    drawBarrel({ lx - 1.6f, 0.f, z - 2.8f });
    drawMushroom({ lx - 5.2f, 0, z + 0.5f }, 0.92f, { 0.08f,0.45f,1.f });
    drawMushroom({ lx - 4.4f, 0, z - 2.0f }, 0.74f, { 0.08f,0.45f,1.f });
    drawMushroom({ lx + 1.2f, 0, z + 6.8f }, 0.82f, { 0.62f,0.08f,1.f });
    drawMushroom({ lx - 7.0f, 0, z - 3.5f }, 0.68f, { 0.05f,0.8f,0.8f });
    drawMushroom({ lx - 2.5f, 0, z - 5.0f }, 0.70f, { 0.08f,0.45f,1.f });
    // Trees surrounding campsite on the left side — natural arc placement
    drawTree({ lx - 10.0f, 0, z - 5.0f }, 1.30f, 40);
    drawTree({ lx - 7.5f,  0, z - 8.0f }, 1.15f, 41);
    drawTree({ lx - 3.0f,  0, z - 9.0f }, 1.22f, 42);
    drawTree({ lx + 2.0f,  0, z - 8.5f }, 1.38f, 43);
    drawTree({ lx + 4.5f,  0, z - 5.5f }, 1.20f, 44);
    drawTree({ lx + 5.0f,  0, z - 1.0f }, 1.32f, 45);
    drawTree({ lx + 4.0f,  0, z + 5.0f }, 1.10f, 46);
    drawTree({ lx - 9.0f,  0, z + 4.0f }, 1.28f, 47);
    drawTree({ lx - 11.f,  0, z + 1.0f }, 1.18f, 48);
    // Additional trees between campsite and road for natural screening
    drawTree({ off.x - 4.5f, 0, z - 3.0f }, 1.05f, 140);
    drawTree({ off.x - 5.0f, 0, z + 2.5f }, 0.95f, 141);
    drawTree({ off.x - 4.0f, 0, z + 6.0f }, 1.12f, 142);

    // -- Fractal Ferns around campsite (left side) --
    drawFractalFern(glm::vec3(lx - 8.0f, 0.0f, z - 4.0f), { 0.0f,1.0f,0.0f }, 0.80f, 4);
    drawFractalFern(glm::vec3(lx + 4.5f, 0.0f, z - 5.5f), { 0.0f,1.0f,0.0f }, 0.90f, 4);
    drawFractalFern(glm::vec3(lx - 6.5f, 0.0f, z + 7.5f), { 0.0f,1.0f,0.0f }, 0.70f, 4);
    drawFractalFern(glm::vec3(lx + 3.0f, 0.0f, z + 8.0f), { 0.0f,1.0f,0.0f }, 0.85f, 4);
    drawFractalFern(glm::vec3(lx - 3.0f, 0.0f, z - 10.0f), { 0.0f,1.0f,0.0f }, 0.75f, 4);
    // Relocated frogs near campsite
    for (int i = 0; i < 3; i++) {
        drawFrog({ lx - 5.0f + i * 2.5f, 0, z + 6.0f }, 0.85f, (float)glfwGetTime(), i);
    }
}

static void drawSceneVillage(glm::vec3 off)
{
    float z = -77.f + off.z;
    const float RX = off.x; // Road X

    // Houses (The Settlement) ??
    // A: Wealthy Manor (Large Half-Timber)
    glm::vec3 hPosA = { RX - 10.f, 0.f, z - 5.f };
    // Ferns + mushrooms near House A
    drawFractalFern(hPosA + glm::vec3(3.1f, 0.0f, 2.2f), { 0.0f,1.0f,0.0f }, 0.65f, 3);
    drawFractalFern(hPosA + glm::vec3(-2.8f, 0.0f, -2.5f), { 0.0f,1.0f,0.0f }, 0.60f, 3);
    drawMushroom(hPosA + glm::vec3(2.5f, 0.0f, -2.0f), 0.45f, { 0.85f,0.08f,0.08f });
    drawMushroom(hPosA + glm::vec3(-3.2f, 0.0f, 1.8f), 0.38f, { 0.85f,0.08f,0.08f });
    drawHalfTimberHouse(hPosA, glm::radians(15.f), 10.45f, true, { 1.0f, 0.98f, 0.92f });
    drawStonePath({ RX - 1.7f, 0, z - 5.f }, hPosA + glm::vec3(2.5f, 0, 0), 1.2f);
    // Boundary fences for manor
    drawFence(hPosA + glm::vec3(0, 0, 4.5f), 0.f, 8.0f);
    drawFence(hPosA + glm::vec3(-4.5f, 0, 0), glm::radians(90.f), 9.0f);
    drawFence(hPosA + glm::vec3(4.5f, 0, 0), glm::radians(90.f), 9.0f);

    // B: Standard Townhouse (Half-Timber)
    glm::vec3 hPosB = { RX + 14.f, 0.f, z + 8.f };
    // Ferns + mushrooms near House B
    drawFractalFern(hPosB + glm::vec3(3.0f, 0.0f, -2.0f), { 0.0f,1.0f,0.0f }, 0.62f, 3);
    drawFractalFern(hPosB + glm::vec3(-2.5f, 0.0f, 2.5f), { 0.0f,1.0f,0.0f }, 0.68f, 3);
    drawMushroom(hPosB + glm::vec3(2.0f, 0.0f, 2.2f), 0.42f, { 0.85f,0.08f,0.08f });
    drawHalfTimberHouse(hPosB, glm::radians(260.f), 1.1f, true, { 0.95f, 0.95f, 1.0f });
    drawStonePath({ RX + 1.7f, 0, z + 8.f }, hPosB + glm::vec3(-2.8f, 0, -1.8f), 1.0f);
    // Boundary fences for farmhouse
    drawFence(hPosB + glm::vec3(0, 0, -3.8f), 0.f, 7.5f);
    drawFence(hPosB + glm::vec3(-3.8f, 0, 0), glm::radians(90.f), 7.5f);

    // C: Rustic Cabin (Wooden)
    glm::vec3 hPosC = { RX - 12.f, 0.f, z + 18.f };
    // Ferns + mushrooms near House C
    drawFractalFern(hPosC + glm::vec3(-2.2f, 0.0f, 2.8f), { 0.0f,1.0f,0.0f }, 0.70f, 3);
    drawMushroom(hPosC + glm::vec3(2.8f, 0.0f, 1.5f), 0.40f, { 0.85f,0.08f,0.08f });
    drawMushroom(hPosC + glm::vec3(-1.5f, 0.0f, -2.8f), 0.35f, { 0.85f,0.08f,0.08f });
    drawWoodenCabin(hPosC, glm::radians(45.f), 1.05f, { 0.45f, 0.35f, 0.25f });
    drawStonePath({ RX - 1.7f, 0, z + 12.f }, hPosC + glm::vec3(2.0f, 0, -1.0f), 0.8f);
    // Simple yard fence
    drawFence(hPosC + glm::vec3(-1.0f, 0, 3.2f), glm::radians(25.f), 6.5f);

    // D: Village Barn (Large utility)
    glm::vec3 hPosD = { RX + 18.f, 0.f, z - 15.f };
    // Ferns + mushrooms near Barn
    drawFractalFern(hPosD + glm::vec3(6.5f, 0.0f, 3.0f), { 0.0f,1.0f,0.0f }, 0.80f, 3);
    drawFractalFern(hPosD + glm::vec3(-6.5f, 0.0f, -3.0f), { 0.0f,1.0f,0.0f }, 0.75f, 3);

    drawFractalIvy(hPosD + glm::vec3(5.22f, 1.5f, 0.f), { 1,0,0 }, 0.8f, 4);



    // Cute frogs near the barn (DELETED - MOVED TO CAMPSITE)


    // Human NPC walking near barn

    // ?? 3. Environmental Scattering (Micro-scenes) ??
    // Well/Gathering area near house A
    glm::vec3 wellP = hPosA + glm::vec3(5.f, 0, 2.f);
    drawStump(wellP, 0.35f, 0.38f);
    // Bezier Well Rope
    drawHangingBanner(wellP + glm::vec3(0, 3.5f, 0), wellP + glm::vec3(0.5f, 2.0f, 0), wellP + glm::vec3(0.1f, 1.0f, 0), { 0.4f, 0.3f, 0.1f });

    drawBarrel(hPosA + glm::vec3(4.5f, 0, 3.2f));
    drawMushroom(hPosA + glm::vec3(3.f, 0, 4.f), 0.82f, { 0.1f, 0.5f, 1.0f });

    // Messy utility area near the barn
    drawBarrel({ RX + 12.f, 0, z - 12.f });
    drawBarrel({ RX + 13.2f, 0, z - 11.5f });
    drawStump({ RX + 15.f, 0, z - 18.f }, 0.4f, 0.42f);

    // Scattered mushrooms around the village houses and streets
    for (int mi = 0; mi < 20; ++mi) {
        float mx = ((rand() % 100) / 100.f) * 40.f - 20.f; // -20 to 20
        float mz = ((rand() % 100) / 100.f) * 40.f - 20.f;
        // Keep clear of the main central road
        if (abs(mx) > 3.0f) {
            glm::vec3 mcap = (mi % 3 == 0) ? glm::vec3{ 0.9f, 0.1f, 0.1f } : glm::vec3{ 0.2f, 0.5f, 0.9f };
            drawMushroom({ RX + mx, 0.f, z + mz }, 0.5f + (mi % 10) * 0.03f, mcap);
        }
    }

    // ?? 4. Natural Elements (Groves) ??
    // Western Grove
    drawTree({ RX - 14.f, 0, z - 20.f }, 1.3f, 50);
    drawTree({ RX - 18.f, 0, z - 15.f }, 1.1f, 51);
    drawTree({ RX - 16.f, 0, z - 25.f }, 1.2f, 52);

    // Eastern Grove
    drawTree({ RX + 22.f, 0, z + 5.f }, 1.25f, 53);
    drawTree({ RX + 20.f, 0, z + 120.f }, 1.05f, 54);
    drawTree({ RX + 24.f, 0, z + 2.f }, 1.15f, 55);

    // Castle backdrop trees
    drawTree({ RX - 8.f,  0, z - 45.f }, 1.1f, 56);
    drawTree({ RX + 12.f, 0, z - 45.f }, 1.2f, 57);
}



static void drawSceneMedievalTown(glm::vec3 off)
{
    float z = -183.f + off.z;
    glm::mat4 m = glm::translate(glm::mat4(1), { 0 + off.x,0.01f,z });
    m = glm::scale(m, { 12.f,0.015f,22.f });
    drw(bxV, bxC, m, {}, 2);

    drawLampPost({ -4.f + off.x,0,z - 15.f });
    drawLampPost({ 4.f + off.x,0,z - 15.f });
    drawLampPost({ -4.f + off.x,0,z - 3.f });
    drawLampPost({ 4.f + off.x,0,z - 3.f });
    drawLampPost({ 0.f + off.x,0,z + 9.f });

    drawHalfTimberHouse({ 9.f + off.x,0,z - 10.f }, 0.f, 1.2f, true);

    drawHalfTimberHouse({ 8.f + off.x,0,z + 8.f }, 0.f, 1.0f, true);
    drawFence({ -8.f + off.x, 0, z + 11.5f }, 0.f, 7.0f);
    drawWoodenCabin({ off.x - 10.f, 0, z + 13.f }, 0.1f, 0.9f);
    drawHalfTimberHouse({ 0.f + off.x,0,z - 18.f }, 0.f, 1.3f, true);
    drawMedievalHall({ 12.f + off.x, 0.f, z - 5.f }, glm::radians(90.f));

    // Barn barrels (Interaction targets)
    drawBarrel({ 5.f + off.x,0,z - 2.f });
    drawBarrel({ 5.6f + off.x,0,z - 1.5f });

    m = glm::translate(glm::mat4(1), { -3.f + off.x,1.1f,z + 5.f });
    m = glm::scale(m, { 1.6f,0.06f,1.2f });
    drw(bxV, bxC, m, { 0.62f,0.22f,0.12f });
    for (int ci : {-1, 1}) for (int ri : {-1, 1}) {
        m = glm::translate(glm::mat4(1), { -3.f + ci * 1.3f + off.x,0.55f,z + 5.f + ri * 1.0f });
        m = glm::scale(m, { 0.06f,0.55f,0.06f });
        drw(cyV, cyC, m, { 0.28f,0.16f,0.08f });
    }
    m = glm::translate(glm::mat4(1), { -3.f + off.x,1.55f,z + 5.f });
    m = glm::scale(m, { 1.8f,0.04f,1.4f });
    drw(bxV, bxC, m, { 0.22f,0.40f,0.18f });

    m = glm::translate(glm::mat4(1), { 2.5f + off.x,0.6f,z + 2.f });
    m = glm::scale(m, { 0.7f,0.6f,0.7f });
    drw(cyV, cyC, m, { 0.44f,0.40f,0.36f });
    m = glm::translate(glm::mat4(1), { 2.5f + off.x,1.25f,z + 2.f });
    m = glm::scale(m, { 0.82f,0.06f,0.82f });
    drw(cyV, cyC, m, { 0.42f,0.38f,0.34f });

    for (int i = 0; i < 5; i++) {
        drawTree({ -14.f + off.x,0,z - 18.f + i * 8.f }, 1.1f + i * 0.05f, 80 + i);
        drawTree({ 14.f + off.x,0,z - 18.f + i * 8.f }, 1.1f + i * 0.05f, 85 + i);
    }
    drawBarrel({ 5.f + off.x,0,z - 2.f });
    drawBarrel({ 5.6f + off.x,0,z - 1.5f });
    drawBench({ -6.f + off.x,0,z + 1.f }, 1.0f);
}

// =============================================================================
// ?? Input ?????????????????????????????????????????????????????????????????????
// =============================================================================
void cbScroll(GLFWwindow*, double, double yo) {
    cam.fov -= (float)yo * 2.5f;
    cam.fov = glm::clamp(cam.fov, 12.f, 105.f);
}
void cbMouse(GLFWwindow*, double xp, double yp) {
    if (!g_captured || g_orbitHouse || g_birdView) return;
    if (cam.firstMouse) { cam.lastX = (float)xp; cam.lastY = (float)yp; cam.firstMouse = false; }
    float dx = (float)xp - cam.lastX, dy = cam.lastY - (float)yp;
    cam.lastX = (float)xp; cam.lastY = (float)yp;
    cam.yaw += dx * cam.sensitivity;
    cam.pitch += dy * cam.sensitivity;
    cam.pitch = glm::clamp(cam.pitch, -89.f, 89.f);
    cam.updateDir();
}
void cbKey(GLFWwindow* win, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (g_captured) { glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_NORMAL); g_captured = false; cam.firstMouse = true; }
        else glfwSetWindowShouldClose(win, true);
    }
    if (key == GLFW_KEY_N && action == GLFW_PRESS) {
        g_day = !g_day;
        g_barnLanternsOn = !g_day; // Keep barn lights in sync when environment changes
    }
    if (key == GLFW_KEY_T && action == GLFW_PRESS) g_rain = !g_rain;

    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        g_birdView = false;
        g_orbitHouse = !g_orbitHouse;
        if (g_orbitHouse) {
            glm::vec3 t = g_orbitTarget;
            float dx = cam.pos.x - t.x, dz = cam.pos.z - t.z;
            g_orbitRadius = (std::max)(6.f, sqrtf(dx * dx + dz * dz));
            g_orbitAngle = atan2f(dz, dx);
        }
        else {
            cam.pitch = glm::degrees(asinf(glm::clamp(cam.front.y, -1.f, 1.f)));
            cam.yaw = glm::degrees(atan2f(cam.front.z, cam.front.x));
        }
    }
    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        g_orbitHouse = false;
        if (!g_birdView) {
            g_birdSavedPos = cam.pos;
            g_birdSavedYaw = cam.yaw; g_birdSavedPitch = cam.pitch; g_birdSavedRoll = cam.roll;
            g_birdView = true;
        }
        else {
            g_birdView = false;
            cam.pos = g_birdSavedPos;
            cam.yaw = g_birdSavedYaw; cam.pitch = g_birdSavedPitch; cam.roll = g_birdSavedRoll;
            cam.updateDir();
        }
    }

    auto toggleOnPress = [&](int k, bool& b) {
        if (key == k && action == GLFW_PRESS) b = !b;
        };
    toggleOnPress(GLFW_KEY_1, g_lightDir);
    toggleOnPress(GLFW_KEY_2, g_lightPoint);
    toggleOnPress(GLFW_KEY_3, g_lightSpot);
    toggleOnPress(GLFW_KEY_5, g_lightAmb);
    toggleOnPress(GLFW_KEY_6, g_lightDiff);
    toggleOnPress(GLFW_KEY_7, g_lightSpec);

    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        g_barnDoorOpen = !g_barnDoorOpen;
        PlaySoundA("SystemDefault", NULL, SND_ASYNC);
    }
    if (key == GLFW_KEY_G && action == GLFW_PRESS)
        g_ceilingFanOn = !g_ceilingFanOn;
    if (key == GLFW_KEY_K && action == GLFW_PRESS)
        g_shutterTargetClosed = !g_shutterTargetClosed;
    if (key == GLFW_KEY_J && action == GLFW_PRESS)
        g_mushBobMode = (g_mushBobMode + 1) % 3;

    // Interaction: O to toggle Barn Lanterns
    if (key == GLFW_KEY_O && action == GLFW_PRESS) {
        g_barnLanternsOn = !g_barnLanternsOn;
        PlaySoundA("SystemDefault", NULL, SND_ASYNC);
    }

    // Fog controls removed.
}

void handleKeys(GLFWwindow* win, float dt) {
    float doorTarget = g_barnDoorOpen ? 1.f : 0.f;
    g_barnDoorFactor += (doorTarget - g_barnDoorFactor) * 5.f * dt;

    if (!g_captured || g_birdView) return;
    float spd = cam.speed * dt;
    bool shiftRev = glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS
        || glfwGetKey(win, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    float rotStep = 55.f * dt * (shiftRev ? -1.f : 1.f);

    if (!g_orbitHouse) {
        glm::vec3 r = cam.right();
        glm::vec3 f = cam.front;

        glm::vec3 move(0.f);
        if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) move += f;
        if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) move -= f;
        if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS) move -= r;
        if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS) move += r;
        if (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) spd *= 1.8f;

        if (glm::length(move) > 0.001f) {
            move = glm::normalize(move) * spd;
            glm::vec3 nextP = cam.pos + move;
            if (!checkObs(nextP)) cam.pos = nextP;
            else {
                glm::vec3 nextX = cam.pos + glm::vec3(move.x, 0, 0);
                if (!checkObs(nextX)) cam.pos.x = nextX.x;
                glm::vec3 nextZ = cam.pos + glm::vec3(0, 0, move.z);
                if (!checkObs(nextZ)) cam.pos.z = nextZ.z;
            }
        }

        if (glfwGetKey(win, GLFW_KEY_E) == GLFW_PRESS) cam.pos.y += spd;
        if (glfwGetKey(win, GLFW_KEY_R) == GLFW_PRESS) cam.pos.y -= spd;

        if (glfwGetKey(win, GLFW_KEY_X) == GLFW_PRESS) { cam.pitch += rotStep; cam.pitch = glm::clamp(cam.pitch, -89.f, 89.f); cam.updateDir(); }
        if (glfwGetKey(win, GLFW_KEY_Y) == GLFW_PRESS) { cam.yaw += rotStep; cam.updateDir(); }
        if (glfwGetKey(win, GLFW_KEY_Z) == GLFW_PRESS) { cam.roll += rotStep; }
    }
}

// ?? Collision registration ??????????????????????????????????????????????????

// =============================================================================
// ?? Main ??????????????????????????????????????????????????????????????????????
// =============================================================================
int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* win = glfwCreateWindow(SCR_W, SCR_H,
        "3D Toy House | WASD E/R X/Y/Z F/B | SPACE=Door G=Fan K=Shutters J=Mush | T=Rain O=Lanterns",
        nullptr, nullptr);

    if (!win) { std::cerr << "Window failed\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    glfwSetScrollCallback(win, cbScroll);
    glfwSetCursorPosCallback(win, cbMouse);
    glfwSetKeyCallback(win, cbKey);

    glfwSetFramebufferSizeCallback(win, [](GLFWwindow*, int w, int h) {
        glViewport(0, 0, w, h);
        });

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cerr << "GLAD failed\n"; return -1; }
    glViewport(0, 0, SCR_W, SCR_H);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_PROGRAM_POINT_SIZE);


    cam.updateDir();

    g_prog = mkProg("vertex.vert", "fragment.frag");
    { auto m = mkBox();  bxV = mkVAO(m, bxC); }
    { auto m = mkCyl();  cyV = mkVAO(m, cyC); }
    { auto m = mkSph();  spV = mkVAO(m, spC); }
    { auto m = mkCone(); cnV = mkVAO(m, cnC); }
    { auto m = mkRoof(); rfV = mkVAO(m, rfC); }
    { auto m = mkStars(); stV = mkVAO(m, stC); }
    { auto m = mkSkyDome(); sdV = mkVAO(m, sdC); }
    initRain();

    // ?? Load Digitized Image Texture ??????????????????????????????????????
    texWall = loadTexture("wall.jpg");
    texWindows = loadTexture("textures/house windows.png");
    texRoof = loadTexture("roof.jpg");
    texWood = loadTexture("textures/medieval_wood_beams_1775394143335.png");
    texStone = loadTexture("road.jpg");
    if (texStone == 0) texStone = loadTexture("stone.jpg");
    if (texStone == 0) texStone = loadTexture("textures/stone.png");
    texPlanks = loadTexture("textures/medieval_wood_beams_1775394143335.png"); // using known wood texture due to missing 191944.png

    // Path texture: prefer a dedicated path/cobble image, fall back to road/stone
    texPath = loadTexture("path.jpg");
    if (texPath == 0) texPath = loadTexture("cobble.jpg");
    if (texPath == 0) texPath = loadTexture("textures/path.png");
    if (texPath == 0) texPath = texStone;   // ultimate fallback

    // Disney house wall texture: soft plaster/paint look
    texHouse = loadTexture("plaster.jpg");
    if (texHouse == 0) texHouse = loadTexture("textures/plaster.png");
    if (texHouse == 0) texHouse = texWall;  // fallback to existing wall texture

    texWindowArch = loadTexture("textures/Screenshot 2026-04-05 191956.png");
    texCastle = loadTexture("roof.jpg");
    texMushroom = loadTexture("textures/mushroom .png");
    texTreeBark = loadTexture("tree_bark.jpg");
    if (texTreeBark == 0) texTreeBark = loadTexture("bark.jpg");
    if (texTreeBark == 0) texTreeBark = loadTexture("textures/tree_bark.png");
    texFern = loadTexture("leafs.jpg");
    texLeaf = loadTexture("leafs.jpg");
    texLeaf2 = loadTexture("leaf1.jpg");


    texHorizon = loadTexture("sky_horizon.jpg");
    glBindTexture(GL_TEXTURE_2D, texHorizon);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    // ?? Grass ground texture (????? — house wall ?? ???? ????? ??) ??????
    texGrass = loadTexture("grass.jpg");
    // fallback: ??? grass.png ?? ???? ????? sample_texture.png
    if (texGrass == 0 || texGrass == (GLuint)-1) texGrass = 0;

    // Default sample for other usage
    GLuint myTex = loadTexture("sample_texture.png");
    // grass ground ? ????? texture ?? ????? procedural matType=1 use ???
    if (texGrass == 0) texGrass = myTex;

    glUseProgram(g_prog);
    u("tex0", 0);



    float prevT = (float)glfwGetTime();

    while (!glfwWindowShouldClose(win))
    {
        float now = (float)glfwGetTime();
        float dt = now - prevT; prevT = now;
        handleKeys(win, dt);
        g_shutterSwing += ((g_shutterTargetClosed ? 1.f : 0.f) - g_shutterSwing) * 3.f * dt;
        if (g_ceilingFanOn) g_fanBladeAngle += dt * 10.f;
        if (g_orbitHouse && !g_birdView) {
            g_orbitAngle += dt * 0.65f;
            float h = glm::clamp(cam.pos.y, 1.4f, 10.f);
            glm::vec3 t = g_orbitTarget;
            cam.pos.x = t.x + cosf(g_orbitAngle) * g_orbitRadius;
            cam.pos.z = t.z + sinf(g_orbitAngle) * g_orbitRadius;
            cam.pos.y = h;
            glm::vec3 aim = t + glm::vec3(0.f, 1.2f, 0.f);
            cam.front = glm::normalize(aim - cam.pos);
        }
        if (g_rain) updateRain(dt);
        else { // rain band ?????? ??? ???? ???? VAO reset ???? ????? ???
        }

        // Thunder Decay
        if (g_thunderTimer > 0) g_thunderTimer -= dt;


        glm::vec3 skyDay{ 0.70f, 0.82f, 0.95f };    // Lighter, hazier sky
        glm::vec3 skyNight{ 0.05f, 0.06f, 0.15f };  // Less pitch black, more night-mist
        glm::vec3 skyRainD{ 0.52f, 0.56f, 0.62f };
        glm::vec3 skyRainN{ 0.04f, 0.06f, 0.12f };
        float df = g_day ? 1.f : 0.f;
        glm::vec3 skyC = g_rain ? (g_day ? skyRainD : skyRainN) : (g_day ? skyDay : skyNight);

        // Thunder Flash Effect
        if (g_thunderTimer > 0) {
            float flash = (g_thunderTimer / 0.5f) * 0.8f;
            skyC += glm::vec3(flash * 0.6f, flash * 0.7f, flash * 1.0f);
        }


        glClearColor(skyC.r, skyC.g, skyC.b, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = g_birdView
            ? glm::lookAt(glm::vec3(0.f, 58.f, 0.f), glm::vec3(0.f, 0.f, 0.f), glm::vec3(0.f, 0.f, -1.f))
            : cam.view();
        int fbW, fbH;
        glfwGetFramebufferSize(win, &fbW, &fbH);
        glm::mat4 proj = glm::perspective(glm::radians(cam.fov), (float)fbW / (float)fbH, 0.05f, 280.f);

        float flk = 1.f + 0.14f * sinf(now * 8.1f) + 0.09f * sinf(now * 13.4f) * sinf(now * 3.3f);
        glm::vec3 fireLPos = FIRE_P + glm::vec3(0, 0.88f, 0);

        glUseProgram(g_prog);
        u("view", view);
        u("projection", proj);
        u("viewPos", cam.pos);
        u("dayFactor", df);
        u("isRaining", (int)g_rain);
        u("time", now);
        u("skyColor", skyC);
        float thunderFlash = 0.0f;
        if (g_thunderTimer > 0) thunderFlash = (g_thunderTimer / 0.6f);
        u("thunderEffect", thunderFlash);
        u("lightDirOn", g_lightDir ? 1.f : 0.f);
        u("lightPointOn", g_lightPoint ? 1.f : 0.f);
        u("lightSpotOn", g_lightSpot ? 1.f : 0.f);
        u("lightAmbOn", g_lightAmb ? 1.f : 0.f);
        u("lightDiffOn", g_lightDiff ? 1.f : 0.f);
        u("lightSpecOn", g_lightSpec ? 1.f : 0.f);

        // Sun slightly behind the player to illuminate fronts of objects
        u("sunDir", glm::normalize(glm::vec3(-0.35f, 1.0f, 0.55f)));
        u("sunColor", glm::vec3(1.0f, 0.96f, 0.82f));
        u("sunIntensity", 1.80f);

        u("moonDir", glm::normalize(glm::vec3(-0.35f, 1.0f, 0.55f)));
        u("moonColor", glm::vec3(0.55f, 0.64f, 0.92f));

        u("firePos", fireLPos);
        u("fireColor", glm::vec3(1.f, 0.50f, 0.08f));
        u("fireIntensity", g_day ? 0.0f : flk * 8.0f);

        u("fogDensity", 0.0f);

        // ?? Drawing Horizon ??
        drawSkyDome();

        // ?? Infinite Grass Ground ??????
        {
            // Center the grass ground on the camera's X and Z to make it endless, locking its texture in the shader
            glm::mat4 m = glm::translate(glm::mat4(1), { cam.pos.x, 0.0f, cam.pos.z });
            m = glm::scale(m, { 450.f, 0.01f, 450.f });
            drwTex(bxV, bxC, m, texGrass, 1);
        }

        // Smooth Bézier path to the Disney house entrance.
        // p0 = player start area, p3 = house porch, p1/p2 = gentle S-curve controls.
        drawBezierPath(
            { 0.0f, 0.f,  7.0f },   // p0 – near camera spawn
            { -1.2f, 0.f,  0.0f },  // p1 – pull left
            { 1.0f, 0.f, -9.0f },  // p2 – pull right
            { 0.0f, 0.f, -14.5f },  // p3 – house porch
            2.6f, 32);               // width, segments

        // Disney two-storied house in the middle.
        drawDisneyHouse({ 0.f, 0.f, -18.f }, glm::radians(0.f), 3.2f, false, { 0.98f, 0.96f, 0.90f });

        // Trees only (user request): no roads, buildings, props, characters, or VFX.
        // Realistic tree bunches — natural clusters with varied spacing and sizes
        static const struct { float x, z; float sc; int seed; } treeBunches[] = {
            // West side — staggered natural clusters (3-4 trees per group)
            // Cluster 1: near road entrance, sparse
            { -14.f,  -28.f, 1.2f, 200 }, { -17.f, -31.f, 1.5f, 201 }, { -19.f, -27.f, 1.0f, 202 },
            // Cluster 2: mid-west, dense copse
            { -22.f,  -48.f, 1.6f, 203 }, { -25.f, -51.f, 1.3f, 204 }, { -20.f, -53.f, 1.7f, 205 }, { -27.f, -46.f, 1.1f, 250 },
            // Cluster 3: further west, scattered
            { -32.f,  -72.f, 1.4f, 206 }, { -35.f, -78.f, 1.6f, 207 }, { -29.f, -82.f, 1.2f, 208 },
            // Cluster 4: west-far, sparse treeline
            { -18.f, -105.f, 1.5f, 209 }, { -23.f,-110.f, 1.3f, 210 }, { -15.f,-112.f, 1.4f, 211 },
            // East side — asymmetric natural clusters
            // Cluster 5: near road, scattered pair
            {  15.f,  -30.f, 1.3f, 220 }, {  19.f, -33.f, 1.1f, 221 },
            // Cluster 6: mid-east, dense grove
            {  24.f,  -50.f, 1.5f, 223 }, {  21.f, -54.f, 1.7f, 224 }, {  28.f, -48.f, 1.2f, 225 }, {  26.f, -56.f, 1.4f, 251 },
            // Cluster 7: east woodland edge
            {  30.f,  -75.f, 1.5f, 226 }, {  34.f, -79.f, 1.3f, 227 }, {  27.f, -83.f, 1.6f, 228 }, {  32.f, -85.f, 1.1f, 252 },
            // Cluster 8: east-far, sporadic
            {  20.f, -108.f, 1.4f, 229 }, {  25.f,-113.f, 1.2f, 230 },
            // Deep background forest edges (both sides) — larger trees
            { -42.f,  -25.f, 1.9f, 240 }, { -48.f, -32.f, 1.7f, 241 }, { -44.f, -38.f, 2.0f, 242 }, { -39.f, -20.f, 1.6f, 253 },
            {  42.f,  -28.f, 1.8f, 243 }, {  47.f, -35.f, 1.6f, 244 }, {  40.f, -22.f, 1.9f, 245 }, {  45.f, -18.f, 1.5f, 254 },
            { -52.f,  -65.f, 1.7f, 246 }, { -56.f, -72.f, 1.9f, 247 }, { -49.f, -60.f, 1.5f, 255 },
            {  52.f,  -68.f, 1.6f, 248 }, {  57.f, -62.f, 1.8f, 249 }, {  49.f, -74.f, 1.4f, 256 },
        };
        for (auto& tb : treeBunches)
            drawTree({ tb.x, 0.f, tb.z }, tb.sc * 1.45f, tb.seed);
        // ?????? ??????? ???? ???
        for (int i = 0; i < 6; i++) {
            drawTree({ -74.f - i * 2.2f, 0, -102.f - i * 1.5f }, (1.1f + i * 0.05f) * 1.45f, 110 + i);
            drawTree({ -86.f + i * 1.5f, 0, -104.f - i * 1.0f }, (1.0f + i * 0.04f) * 1.45f, 116 + i);
        }
        // ????? ??????? ???? ???
        for (int i = 0; i < 6; i++) {
            drawTree({ 74.f + i * 2.2f, 0, -102.f - i * 1.5f }, (1.1f + i * 0.05f) * 1.45f, 122 + i);
            drawTree({ 86.f - i * 1.5f, 0, -104.f - i * 1.0f }, (1.0f + i * 0.04f) * 1.45f, 128 + i);
        }
        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}