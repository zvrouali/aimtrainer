#include "gl_util.h"
#include "glb_loader.h"
#include "font5x7.h"
#include "recoil_data.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

struct Gun {
    const char* name;
    const char* model;
    int cat;
    float rpm;
    int mag;
    bool autoFire;
    float reload;
    int pat;
    float scale;
    int pellets;
    float vmLen;
    float vmX, vmY, vmZ;
    float vmYaw;
};

static const Gun guns[] = {
    {"CZ75-Auto",     "cz75a_counter_strike_2.glb",      1, 600.f,  12, true,  2.8f, 3, 1.00f, 1, 0.42f, 0.24f, -0.21f, -0.58f,  0.06f},
    {"Desert Eagle",  "deagle_counter_strike_2.glb",     1, 267.f,   7, false, 2.2f, 3, 1.40f, 1, 0.46f, 0.24f, -0.21f, -0.58f,  0.06f},
    {"Dual Berettas", "dual_elite_counter_strike_2.glb", 1, 500.f,  30, false, 3.8f, 3, 0.60f, 1, 0.42f, 0.00f, -0.19f, -0.60f,  0.00f},
    {"PP-Bizon",      "bizon_counter_strike_2.glb",      2, 750.f,  64, true,  2.4f, 2, 0.75f, 1, 0.72f, 0.25f, -0.20f, -0.60f,  0.07f},
    {"MP7",           "mp7_counter_strike_2.glb",        2, 750.f,  30, true,  3.1f, 2, 0.80f, 1, 0.62f, 0.24f, -0.21f, -0.58f,  0.07f},
    {"MP9",           "mp9_counter_strike_2.glb",        2, 857.f,  30, true,  2.1f, 2, 1.00f, 1, 0.64f, 0.24f, -0.20f, -0.58f,  0.07f},
    {"AK-47",         "ak47_counter_strike_2.glb",       3, 600.f,  30, true,  2.5f, 0, 1.00f, 1, 0.86f, 0.26f, -0.22f, -0.62f,  0.07f},
    {"AUG",           "aug_counter_strike_2.glb",        3, 600.f,  30, true,  3.8f, 1, 0.85f, 1, 0.78f, 0.26f, -0.23f, -0.60f,  0.07f},
    {"Galil AR",      "galil_ar_counter_strike_2.glb",   3, 666.f,  35, true,  3.0f, 0, 0.85f, 1, 0.84f, 0.26f, -0.22f, -0.62f,  0.07f},
    {"M4A1-S",        "m4a1s_counter_strike_2.glb",      3, 600.f,  20, true,  3.1f, 1, 0.80f, 1, 0.94f, 0.26f, -0.22f, -0.66f,  0.07f},
    {"M4A4",          "m4a4_counter_strike_2.glb",       3, 666.f,  30, true,  3.1f, 1, 1.00f, 1, 0.86f, 0.26f, -0.22f, -0.62f,  0.07f},
    {"AWP",           "awp_counter_strike_2.glb",        4, 41.2f,   5, false, 3.7f, 3, 0.00f, 1, 1.06f, 0.27f, -0.23f, -0.70f,  0.06f},
    {"Negev",         "negev_counter_strike_2.glb",      5, 800.f, 150, true,  5.7f, 2, 1.20f, 1, 0.96f, 0.28f, -0.24f, -0.66f,  0.07f},
};
static const int GUNS = sizeof(guns) / sizeof(guns[0]);
static const int IDX_AK47 = 6;
static const int IDX_AWP  = 11;

struct V { float x, y, z; };
struct Key { int n; float x, y; };
static const std::vector<Key> pats[4] = {
    {{0,0,0},{2,0,.7f},{5,.2f,4},{8,.3f,7},{11,-1.8f,8},{14,-2.8f,8.5f},{18,1,8.8f},{22,3,9},{26,0,9.3f},{29,-2,9.2f}},
    {{0,0,0},{2,0,.6f},{5,.2f,3},{9,.5f,5.5f},{13,-1.5f,6},{17,-2.5f,6.3f},{21,.5f,6.5f},{25,2,6.4f},{29,1,6.6f}},
    {{0,0,0},{3,0,1.2f},{8,-.5f,4.5f},{13,1.5f,5.5f},{18,-1.5f,6},{24,1.5f,6.2f},{29,-1,6}},
    {{0,0,0},{1,0,1},{4,.3f,3},{8,-.5f,4}}
};

static const float PI = 3.14159265f, RAD = PI / 180.f;
static float rnd(float a, float b) { return a + (b - a) * SDL_randf(); }
static V dirOf(float yawDeg, float pitchDeg) {
    return {cosf(pitchDeg*RAD)*sinf(yawDeg*RAD), sinf(pitchDeg*RAD), cosf(pitchDeg*RAD)*cosf(yawDeg*RAD)};
}

struct Ball { V p; float r, vx, vy; };
enum Mode { STATIC_AIM, MOVING, HOLD, FLICK, SPRAY };
static const char* modeNames[] = {"STATIC", "MOVING", "AWP HOLD", "AWP FLICK", "SPRAY"};
static const char* catNames[] = {"", "PISTOL", "SMG", "RIFLE", "SNIPER", "HEAVY"};

static SDL_Window* win = nullptr;
static SDL_GLContext glCtx = nullptr;
static int W = 1280, H = 720;
static int mode = 0, gi = IDX_AK47, ammo = 30, shot = 0, zoom = 0, rezoom = 0;
static int hits = 0, shots = 0, kills = 0, missed = 0;
static float yaw = 0, pitch = 0, sens = 1.f, zoomRatio = 1.f, sprayDist = 500.f;
static double now = 0, nextShot = 0, reloadEnd = 0, born = 0, showAt = 0, zoomAt = 0, lastShot = -10.0;
static double equipAt = -10.0, inspectAt = -10.0, hitAt = -10.0;
static float reactSum = 0, punchX = 0, punchY = 0;
static float swayX = 0, swayY = 0;
static bool guide = true;
static bool followRecoil = true;
static float chSize = 6.f;
static float chThick = 2.f;
static float chGap = 3.f;
static float chOutlineThick = 1.f;
static float chAlpha = 255.f;
static int chR = 25, chG = 255, chB = 90;
static bool chDot = false;
static bool chOutline = false;
static bool chTStyle = false;
static int bgStyle = 0;
static int menuTab = 0;

struct BgTheme {
    const char* name;
    float clear[3];
    float floor[3], ceil[3], back[3], side[3];
    float gridFloor[4], gridWall[4], gridCeil[4];
    float holdWall[3];
    float target[3], targetRim[3];
};

static const BgTheme bgThemes[6] = {
    {"CYBER",
     {0.045f,0.060f,0.095f},
     {0.055f,0.072f,0.100f}, {0.035f,0.048f,0.075f}, {0.048f,0.065f,0.095f}, {0.042f,0.058f,0.088f},
     {0.00f,0.62f,0.75f,0.28f}, {0.00f,0.55f,0.68f,0.22f}, {0.00f,0.45f,0.60f,0.16f},
     {0.26f,0.21f,0.16f},
     {0.15f,0.92f,1.00f}, {0.00f,0.90f,1.00f}},
    {"LIGHT",
     {0.80f,0.83f,0.87f},
     {0.72f,0.76f,0.81f}, {0.86f,0.89f,0.92f}, {0.79f,0.82f,0.86f}, {0.75f,0.79f,0.84f},
     {0.24f,0.30f,0.38f,0.28f}, {0.28f,0.34f,0.42f,0.22f}, {0.35f,0.40f,0.48f,0.18f},
     {0.42f,0.36f,0.30f},
     {0.92f,0.18f,0.18f}, {1.00f,0.30f,0.20f}},
    {"DUST",
     {0.62f,0.53f,0.40f},
     {0.56f,0.46f,0.33f}, {0.69f,0.62f,0.50f}, {0.64f,0.53f,0.38f}, {0.59f,0.49f,0.35f},
     {0.34f,0.25f,0.15f,0.30f}, {0.38f,0.28f,0.17f,0.22f}, {0.46f,0.38f,0.28f,0.16f},
     {0.38f,0.30f,0.21f},
     {0.05f,0.78f,0.88f}, {0.10f,0.92f,1.00f}},
    {"SUNSET",
     {0.10f,0.05f,0.16f},
     {0.12f,0.05f,0.19f}, {0.06f,0.03f,0.11f}, {0.16f,0.07f,0.21f}, {0.11f,0.05f,0.17f},
     {0.95f,0.24f,0.62f,0.35f}, {0.95f,0.48f,0.22f,0.22f}, {0.55f,0.20f,0.80f,0.18f},
     {0.28f,0.15f,0.24f},
     {0.15f,0.95f,0.90f}, {0.20f,1.00f,0.95f}},
    {"DARK",
     {0.012f,0.014f,0.018f},
     {0.022f,0.024f,0.028f}, {0.014f,0.016f,0.020f}, {0.020f,0.022f,0.026f}, {0.018f,0.020f,0.024f},
     {0.35f,0.38f,0.44f,0.16f}, {0.32f,0.35f,0.40f,0.12f}, {0.28f,0.30f,0.35f,0.10f},
     {0.16f,0.14f,0.12f},
     {0.00f,0.95f,1.00f}, {0.00f,0.95f,1.00f}},
    {"FOREST",
     {0.11f,0.16f,0.12f},
     {0.13f,0.18f,0.12f}, {0.09f,0.14f,0.11f}, {0.14f,0.20f,0.14f}, {0.12f,0.17f,0.12f},
     {0.38f,0.58f,0.38f,0.26f}, {0.36f,0.54f,0.36f,0.20f}, {0.32f,0.48f,0.34f,0.15f},
     {0.25f,0.20f,0.14f},
     {1.00f,0.42f,0.10f}, {1.00f,0.55f,0.15f}},
};
static const int BG_COUNT = sizeof(bgThemes) / sizeof(bgThemes[0]);
static bool menuOpen = false;
static bool runApp = true;
static double pauseRemNext = 0.0, pauseRemReload = 0.0, pauseRemShow = 0.0, pauseAgeBorn = 0.0;
static float mouseX = 0.f, mouseY = 0.f;
static int dragSlider = 0;
static SDL_AudioStream* snd = nullptr;
static Ball ball;
static std::vector<V> holes;
static std::vector<SDL_FPoint> custom;
static GLBModel weaponModels[GUNS];

static GLuint vmProg = 0, worldProg = 0, uiProg = 0;
static GLuint whiteTex = 0;
static GLuint uiVao = 0, uiVbo = 0;
static GLuint worldVao = 0, worldVbo = 0;
static GLuint sphereVao = 0, sphereVbo = 0;
static GLsizei sphereVerts = 0;

static const char* VM_VS = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNorm;
layout(location=2) in vec2 aUV;
layout(location=3) in vec4 aTan;
uniform mat4 uMVP;
uniform mat4 uModel;
out vec3 vWorldPos;
out vec3 vNorm;
out vec2 vUV;
out vec4 vTan;
void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    mat3 nm = mat3(uModel);
    vNorm = normalize(nm * aNorm);
    vTan = vec4(normalize(nm * aTan.xyz), aTan.w);
    vUV = aUV;
    gl_Position = uMVP * vec4(aPos, 1.0);
})";

static const char* VM_FS = R"(#version 330 core
in vec3 vWorldPos;
in vec3 vNorm;
in vec2 vUV;
in vec4 vTan;
uniform sampler2D uBaseTex;
uniform sampler2D uNormTex;
uniform sampler2D uMRTex;
uniform int uHasBase;
uniform int uHasNorm;
uniform int uHasMR;
uniform vec4 uBaseColor;
uniform float uMetallic;
uniform float uRoughness;
uniform float uFlash;
uniform vec3 uFlashPos;
out vec4 FragColor;

void main() {
    vec4 albedoSample = uHasBase != 0 ? texture(uBaseTex, vUV) : vec4(1.0);
    vec3 albedo = albedoSample.rgb * uBaseColor.rgb;
    float alpha = albedoSample.a * uBaseColor.a;
    if (alpha < 0.05) discard;

    float rough = uRoughness;
    float metal = uMetallic;
    if (uHasMR != 0) {
        vec3 mr = texture(uMRTex, vUV).rgb;
        rough = clamp(mr.g * (uRoughness > 0.01 ? uRoughness : 1.0), 0.08, 1.0);
        metal = clamp(mr.b, 0.0, 1.0);
    }

    vec3 N = normalize(vNorm);
    if (uHasNorm != 0) {
        vec3 T = normalize(vTan.xyz - N * dot(N, vTan.xyz));
        vec3 B = cross(N, T) * vTan.w;
        vec3 nMap = texture(uNormTex, vUV).xyz * 2.0 - 1.0;
        N = normalize(T * nMap.x + B * nMap.y + N * nMap.z);
    }
    if (!gl_FrontFacing) N = -N;

    vec3 V = normalize(-vWorldPos);
    vec3 L1 = normalize(vec3(0.45, 0.85, 0.55));
    vec3 L2 = normalize(vec3(-0.7, 0.35, 0.35));
    vec3 L3 = normalize(vec3(0.0, -0.5, 0.8));

    vec3 F0 = mix(vec3(0.04), albedo, metal);
    float shininess = mix(128.0, 8.0, rough * rough);
    float specScale = mix(0.35, 1.15, metal) * (1.0 - rough * 0.55);

    float ndl1 = max(dot(N, L1), 0.0);
    vec3 H1 = normalize(L1 + V);
    float spec1 = pow(max(dot(N, H1), 0.0), shininess) * specScale;

    float ndl2 = max(dot(N, L2), 0.0);
    vec3 H2 = normalize(L2 + V);
    float spec2 = pow(max(dot(N, H2), 0.0), shininess * 0.7) * specScale * 0.45;

    vec3 hemi = mix(vec3(0.11, 0.13, 0.18), vec3(0.30, 0.36, 0.46), N.y * 0.5 + 0.5);
    float rim = pow(1.0 - max(dot(N, V), 0.0), 3.0) * 0.38;
    vec3 rimCol = vec3(0.28, 0.68, 0.95);

    vec3 diffCol = albedo * (1.0 - metal * 0.65);
    vec3 col = diffCol * (hemi + vec3(1.05, 0.98, 0.90) * ndl1 + vec3(0.42, 0.56, 0.78) * ndl2 + vec3(0.12, 0.15, 0.22) * max(dot(N, L3), 0.0));
    col += F0 * (spec1 * vec3(1.1, 1.04, 0.95) + spec2 * vec3(0.6, 0.75, 1.0)) + vec3(spec1 * 0.18);
    col += rimCol * rim * (0.4 + 0.6 * metal);

    if (uFlash > 0.001) {
        vec3 toF = uFlashPos - vWorldPos;
        float dist = length(toF);
        vec3 LF = toF / max(dist, 0.01);
        float att = uFlash / (1.0 + dist * dist * 5.0);
        col += (diffCol * max(dot(N, LF), 0.0) + F0 * 0.5) * vec3(1.0, 0.65, 0.25) * att * 2.5;
    }

    col = col / (col + vec3(1.0));
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    FragColor = vec4(col, alpha);
})";

static const char* WORLD_VS = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNorm;
layout(location=2) in vec4 aCol;
uniform mat4 uMVP;
uniform mat4 uModel;
out vec3 vWorldPos;
out vec3 vNorm;
out vec4 vCol;
void main() {
    vec4 wp = uModel * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    vNorm = mat3(uModel) * aNorm;
    vCol = aCol;
    gl_Position = uMVP * vec4(aPos, 1.0);
})";

static const char* WORLD_FS = R"(#version 330 core
in vec3 vWorldPos;
in vec3 vNorm;
in vec4 vCol;
uniform int uLit;
uniform vec3 uCamPos;
uniform vec3 uFogCol;
uniform vec3 uTint;
uniform vec3 uRimCol;
out vec4 FragColor;
void main() {
    vec3 col = vCol.rgb;
    if (uLit == 1) {
        vec3 N = normalize(vNorm);
        vec3 L = normalize(vec3(0.4, 0.75, -0.5));
        vec3 V = normalize(uCamPos - vWorldPos);
        vec3 H = normalize(L + V);
        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), 48.0);
        float rim = pow(1.0 - max(dot(N, V), 0.0), 2.5);
        col = uTint * (0.30 + 0.78 * diff) + vec3(0.95, 1.0, 1.0) * spec * 0.50 + uRimCol * rim * 0.45;
    } else if (uLit == 2) {
        float d = length(vWorldPos);
        float fog = clamp((d - 700.0) / 1800.0, 0.0, 0.78);
        col = mix(col, uFogCol, fog);
    }
    FragColor = vec4(col, vCol.a);
})";

static const char* UI_VS = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec4 aCol;
uniform mat4 uOrtho;
out vec4 vCol;
void main() {
    vCol = aCol;
    gl_Position = uOrtho * vec4(aPos, 0.0, 1.0);
})";

static const char* UI_FS = R"(#version 330 core
in vec4 vCol;
out vec4 FragColor;
void main() { FragColor = vCol; })";

struct UIVert { float x, y, r, g, b, a; };
static std::vector<UIVert> uiBatch;

struct WorldVert { float x, y, z, nx, ny, nz, r, g, b, a; };
static std::vector<WorldVert> lineBatch;
static std::vector<WorldVert> triBatch;

static void initShaders() {
    vmProg = linkProgram(VM_VS, VM_FS);
    worldProg = linkProgram(WORLD_VS, WORLD_FS);
    uiProg = linkProgram(UI_VS, UI_FS);

    uint8_t px[4] = {255, 255, 255, 255};
    glGenTextures(1, &whiteTex);
    glBindTexture(GL_TEXTURE_2D, whiteTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);

    glp.GenVertexArrays(1, &uiVao);
    glp.GenBuffers(1, &uiVbo);
    glp.BindVertexArray(uiVao);
    glp.BindBuffer(GL_ARRAY_BUFFER, uiVbo);
    glp.EnableVertexAttribArray(0);
    glp.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UIVert), reinterpret_cast<void*>(0));
    glp.EnableVertexAttribArray(1);
    glp.VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(UIVert), reinterpret_cast<void*>(8));

    glp.GenVertexArrays(1, &worldVao);
    glp.GenBuffers(1, &worldVbo);
    glp.BindVertexArray(worldVao);
    glp.BindBuffer(GL_ARRAY_BUFFER, worldVbo);
    glp.EnableVertexAttribArray(0);
    glp.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(WorldVert), reinterpret_cast<void*>(0));
    glp.EnableVertexAttribArray(1);
    glp.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(WorldVert), reinterpret_cast<void*>(12));
    glp.EnableVertexAttribArray(2);
    glp.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(WorldVert), reinterpret_cast<void*>(24));

    std::vector<WorldVert> sv;
    const int stacks = 18, slices = 28;
    auto pushS = [&](float th, float ph) {
        float x = sinf(th)*cosf(ph), y = cosf(th), z = sinf(th)*sinf(ph);
        sv.push_back({x, y, z, x, y, z, 0.15f, 0.92f, 1.0f, 1.0f});
    };
    for (int i = 0; i < stacks; i++) {
        float t0 = PI * i / stacks, t1 = PI * (i + 1) / stacks;
        for (int j = 0; j < slices; j++) {
            float p0 = 2 * PI * j / slices, p1 = 2 * PI * (j + 1) / slices;
            pushS(t0, p0); pushS(t1, p0); pushS(t1, p1);
            pushS(t0, p0); pushS(t1, p1); pushS(t0, p1);
        }
    }
    sphereVerts = GLsizei(sv.size());
    glp.GenVertexArrays(1, &sphereVao);
    glp.GenBuffers(1, &sphereVbo);
    glp.BindVertexArray(sphereVao);
    glp.BindBuffer(GL_ARRAY_BUFFER, sphereVbo);
    glp.BufferData(GL_ARRAY_BUFFER, GLsizeiptr(sv.size() * sizeof(WorldVert)), sv.data(), GL_STATIC_DRAW);
    glp.EnableVertexAttribArray(0);
    glp.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(WorldVert), reinterpret_cast<void*>(0));
    glp.EnableVertexAttribArray(1);
    glp.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(WorldVert), reinterpret_cast<void*>(12));
    glp.EnableVertexAttribArray(2);
    glp.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(WorldVert), reinterpret_cast<void*>(24));
    glp.BindVertexArray(0);
}

static void uiQuad(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
    uiBatch.push_back({x0, y0, r, g, b, a});
    uiBatch.push_back({x1, y0, r, g, b, a});
    uiBatch.push_back({x1, y1, r, g, b, a});
    uiBatch.push_back({x0, y0, r, g, b, a});
    uiBatch.push_back({x1, y1, r, g, b, a});
    uiBatch.push_back({x0, y1, r, g, b, a});
}
static void uiBox(float x, float y, float w, float h, float r, float g, float b, float a) {
    uiQuad(x, y, x + w, y + h, r, g, b, a);
}
static void uiTri(float x0, float y0, float x1, float y1, float x2, float y2,
                  float r0, float g0, float b0, float a0,
                  float r1, float g1, float b1, float a1,
                  float r2, float g2, float b2, float a2) {
    uiBatch.push_back({x0, y0, r0, g0, b0, a0});
    uiBatch.push_back({x1, y1, r1, g1, b1, a1});
    uiBatch.push_back({x2, y2, r2, g2, b2, a2});
}
static void uiCircle(float cx, float cy, float rad, float r, float g, float b, float a, float outerA = -1.f) {
    if (outerA < 0.f) outerA = a;
    const int seg = 32;
    for (int i = 0; i < seg; i++) {
        float t0 = 2.f * PI * i / seg, t1 = 2.f * PI * (i + 1) / seg;
        uiTri(cx, cy, cx + cosf(t0)*rad, cy + sinf(t0)*rad, cx + cosf(t1)*rad, cy + sinf(t1)*rad,
              r, g, b, a, r, g, b, outerA, r, g, b, outerA);
    }
}
static void uiLine(float x0, float y0, float x1, float y1, float t, float r, float g, float b, float a) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx*dx + dy*dy);
    if (len < 0.001f) return;
    float nx = -dy / len * t * 0.5f, ny = dx / len * t * 0.5f;
    uiTri(x0+nx, y0+ny, x1+nx, y1+ny, x1-nx, y1-ny, r, g, b, a, r, g, b, a, r, g, b, a);
    uiTri(x0+nx, y0+ny, x1-nx, y1-ny, x0-nx, y0-ny, r, g, b, a, r, g, b, a, r, g, b, a);
}
static float textWidth(const char* s, float scale) {
    return float(std::strlen(s)) * 6.f * scale;
}
static void uiText(float x, float y, const char* s, float scale, float r, float g, float b, float a = 1.f) {
    float cx = x;
    for (const char* p = s; *p; p++) {
        const uint8_t* col = glyph5x7(*p);
        for (int i = 0; i < 5; i++) {
            uint8_t bits = col[i];
            for (int j = 0; j < 7; j++) {
                if (bits & (1 << j)) uiBox(cx + i*scale, y + j*scale, scale, scale, r, g, b, a);
            }
        }
        cx += 6.f * scale;
    }
}
static void flushUI() {
    if (uiBatch.empty()) return;
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glp.UseProgram(uiProg);
    Mat4 ortho = Mat4::ortho(0, float(W), float(H), 0);
    glp.UniformMatrix4fv(glp.GetUniformLocation(uiProg, "uOrtho"), 1, GL_FALSE, ortho.m);
    glp.BindVertexArray(uiVao);
    glp.BindBuffer(GL_ARRAY_BUFFER, uiVbo);
    glp.BufferData(GL_ARRAY_BUFFER, GLsizeiptr(uiBatch.size() * sizeof(UIVert)), uiBatch.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(uiBatch.size()));
    uiBatch.clear();
}

static float vfov() { return zoom == 0 ? 73.74f : 2 * atanf(tanf((zoom == 1 ? 40 : 10) * RAD / 2) * .75f) / RAD; }
static float focal() { return (H / 2.f) / tanf(vfov() * RAD / 2); }

static bool project(V p, float& sx, float& sy) {
    float y = (yaw + punchX * CS2_VIEW_RECOIL_TRACKING) * RAD;
    float t = (pitch + punchY * CS2_VIEW_RECOIL_TRACKING) * RAD;
    float x1 = p.x*cosf(y) - p.z*sinf(y), z1 = p.x*sinf(y) + p.z*cosf(y);
    float y2 = p.y*cosf(t) - z1*sinf(t), z2 = p.y*sinf(t) + z1*cosf(t);
    if (z2 < 1) return false;
    sx = W / 2.f + x1 / z2 * focal();
    sy = H / 2.f - y2 / z2 * focal();
    return true;
}

static Mat4 worldViewMatrix() {
    float y = (yaw + punchX * CS2_VIEW_RECOIL_TRACKING) * RAD;
    float t = (pitch + punchY * CS2_VIEW_RECOIL_TRACKING) * RAD;
    Mat4 flipZ = Mat4::scale(1.f, 1.f, -1.f);
    Mat4 rot = Mat4::mul(Mat4::rotX(-t), Mat4::rotY(y));
    return Mat4::mul(rot, flipZ);
}

static void blip(float freq, float len, float vol) {
    if (!snd) return;
    std::vector<float> a(int(48000 * len));
    for (size_t i = 0; i < a.size(); i++)
        a[i] = sinf(2 * PI * freq * i / 48000) * vol * (1 - float(i) / a.size());
    SDL_ClearAudioStream(snd);
    SDL_PutAudioStreamData(snd, a.data(), int(a.size() * sizeof(float)));
}

static void ensureModelLoaded(int idx) {
    if (idx < 0 || idx >= GUNS || weaponModels[idx].loaded) return;
    std::string path = std::string("three_d/") + guns[idx].model;
    weaponModels[idx].load(path);
}

static void spawn() {
    float dist = rnd(350, 1500), side = SDL_randf() < .5f ? -1.f : 1.f;
    float a = rnd(-30, 30), e = rnd(-6, 12);
    ball.r = rnd(7, 22);
    ball.vx = ball.vy = 0;
    if (mode == MOVING) { ball.vx = side * rnd(100, 250); ball.vy = rnd(-50, 50); }
    if (mode == HOLD) {
        a = side * 12; e = 0; dist = rnd(700, 1500); ball.r = 14;
        showAt = now + rnd(1, 3.5f);
    } else showAt = now;
    V d = dirOf(a, e);
    ball.p = {d.x*dist, d.y*dist, d.z*dist};
    if (mode == HOLD) ball.vx = -side * 250 * dist / 900;
    if (mode == SPRAY) { ball.p = {0, 0, sprayDist}; ball.r = 16; }
    born = showAt;
    if (menuOpen) {
        pauseRemShow = std::max(0.0, showAt - now);
        pauseAgeBorn = 0.0;
    }
}

static void loadPattern() {
    custom.clear();
    std::ifstream f(std::string("data/sprays/") + guns[gi].name + ".csv");
    std::string line;
    float x, y;
    while (std::getline(f, line))
        if (std::sscanf(line.c_str(), "%f,%f", &x, &y) == 2) custom.push_back({x, y});
}

static SDL_FPoint recoil(int n) {
    if (!custom.empty()) return custom[std::min(std::max(n, 0), (int)custom.size() - 1)];
    const auto& tbl = getWeaponRecoilTable(guns[gi].name);
    if (tbl.empty()) return {0.f, 0.f};
    int idx = std::min(std::max(n, 0), int(tbl.size()) - 1);
    return {tbl[idx].x, tbl[idx].y};
}

static void equip(int i) {
    gi = (i + GUNS) % GUNS;
    ensureModelLoaded(gi);
    ammo = guns[gi].mag;
    shot = zoom = rezoom = 0;
    reloadEnd = 0;
    equipAt = now;
    inspectAt = -10.0;
    nextShot = menuOpen ? 0.0 : now + 0.15;
    pauseRemNext = 0.0;
    pauseRemReload = 0.0;
    holes.clear();
    loadPattern();
}

static void setMode(int m) {
    mode = m;
    hits = shots = kills = missed = 0;
    reactSum = 0;
    yaw = pitch = 0;
    holes.clear();
    if (m == HOLD || m == FLICK) equip(IDX_AWP);
    spawn();
}

static void reload() {
    if (reloadEnd == 0 && ammo < guns[gi].mag) {
        reloadEnd = now + guns[gi].reload;
        zoom = rezoom = 0;
        inspectAt = -10.0;
    }
}

static void fire() {
    const Gun& g = guns[gi];
    if (reloadEnd > 0 || now < nextShot) return;
    if (ammo <= 0) { reload(); return; }
    nextShot = now + 60.0 / g.rpm;
    lastShot = now;
    inspectAt = -10.0;
    ammo--;
    shots++;
    SDL_FPoint off = recoil(shot);
    float spread = g.pellets > 1 ? 2.5f : .05f;
    if (g.cat == 4 && (zoom == 0 || now - zoomAt < .2)) spread = g.pat == 3 ? 3.5f : .5f;
    bool hit = false;
    blip(g.cat == 4 ? 90.f : 160.f, .05f, .2f);
    for (int i = 0; i < g.pellets; i++) {
        V d = dirOf(yaw + off.x + rnd(-spread, spread), pitch + off.y + rnd(-spread, spread));
        float along = d.x*ball.p.x + d.y*ball.p.y + d.z*ball.p.z;
        float c2 = ball.p.x*ball.p.x + ball.p.y*ball.p.y + ball.p.z*ball.p.z;
        if (now >= showAt && (mode != HOLD || fabsf(atan2f(ball.p.x, ball.p.z)) < 8 * RAD) && along > 0 && c2 - along*along <= ball.r*ball.r) hit = true;
        if (mode == SPRAY) holes.push_back({d.x*sprayDist/d.z, d.y*sprayDist/d.z, sprayDist});
    }
    shot++;
    if (holes.size() > 300) holes.erase(holes.begin(), holes.begin() + 100);
    if (hit) {
        hits++;
        hitAt = now;
        blip(1400, .08f, .25f);
        if (mode != SPRAY) {
            kills++;
            reactSum += float(now - born);
            spawn();
        }
    }
    if (g.cat == 4 && !g.autoFire && zoom) { rezoom = zoom; zoom = 0; }
}

static void drawRoomAndWalls(const Mat4& vp) {
    const BgTheme& th = bgThemes[std::clamp(bgStyle, 0, BG_COUNT - 1)];
    lineBatch.clear();
    triBatch.clear();
    const float X = 1100, Y0 = -120, Y1 = 500, Z0 = -300, Z1 = 1800;

    auto addQuad = [&](V a, V b, V c, V d, float r, float g, float bl, float al) {
        triBatch.push_back({a.x,a.y,a.z, 0,1,0, r,g,bl,al});
        triBatch.push_back({b.x,b.y,b.z, 0,1,0, r,g,bl,al});
        triBatch.push_back({c.x,c.y,c.z, 0,1,0, r,g,bl,al});
        triBatch.push_back({a.x,a.y,a.z, 0,1,0, r,g,bl,al});
        triBatch.push_back({c.x,c.y,c.z, 0,1,0, r,g,bl,al});
        triBatch.push_back({d.x,d.y,d.z, 0,1,0, r,g,bl,al});
    };
    addQuad({-X,Y0,Z0},{X,Y0,Z0},{X,Y0,Z1},{-X,Y0,Z1}, th.floor[0],th.floor[1],th.floor[2],1.f);
    addQuad({-X,Y1,Z0},{-X,Y1,Z1},{X,Y1,Z1},{X,Y1,Z0}, th.ceil[0],th.ceil[1],th.ceil[2],1.f);
    addQuad({-X,Y0,Z1},{X,Y0,Z1},{X,Y1,Z1},{-X,Y1,Z1}, th.back[0],th.back[1],th.back[2],1.f);
    addQuad({-X,Y0,Z0},{-X,Y0,Z1},{-X,Y1,Z1},{-X,Y1,Z0}, th.side[0],th.side[1],th.side[2],1.f);
    addQuad({X,Y0,Z1},{X,Y0,Z0},{X,Y1,Z0},{X,Y1,Z1}, th.side[0],th.side[1],th.side[2],1.f);

    if (mode == HOLD) {
        for (int s = -1; s <= 1; s += 2) {
            V a = dirOf(s * 8.f, 0), b = dirOf(s * 20.f, 0);
            addQuad({a.x*690,130,a.z*690},{b.x*690,130,b.z*690},{b.x*690,-120,b.z*690},{a.x*690,-120,a.z*690},
                    th.holdWall[0],th.holdWall[1],th.holdWall[2],1.f);
        }
    }

    auto addLine = [&](V a, V b, const float c[4]) {
        lineBatch.push_back({a.x,a.y,a.z, 0,1,0, c[0],c[1],c[2],c[3]});
        lineBatch.push_back({b.x,b.y,b.z, 0,1,0, c[0],c[1],c[2],c[3]});
    };
    for (float x = -X; x <= X; x += 137.5f) {
        addLine({x,Y0+0.5f,Z0},{x,Y0+0.5f,Z1}, th.gridFloor);
        addLine({x,Y0,Z1-0.5f},{x,Y1,Z1-0.5f}, th.gridWall);
        addLine({x,Y1-0.5f,Z0},{x,Y1-0.5f,Z1}, th.gridCeil);
    }
    for (float z = Z0; z <= Z1; z += 150) {
        addLine({-X,Y0+0.5f,z},{X,Y0+0.5f,z}, th.gridFloor);
        addLine({-X,Y1-0.5f,z},{X,Y1-0.5f,z}, th.gridCeil);
        addLine({-X+0.5f,Y0,z},{-X+0.5f,Y1,z}, th.gridWall);
        addLine({X-0.5f,Y0,z},{X-0.5f,Y1,z}, th.gridWall);
    }
    for (float y = Y0; y <= Y1; y += 124) {
        addLine({-X,y,Z1-0.5f},{X,y,Z1-0.5f}, th.gridWall);
        addLine({-X+0.5f,y,Z0},{-X+0.5f,y,Z1}, th.gridWall);
        addLine({X-0.5f,y,Z0},{X-0.5f,y,Z1}, th.gridWall);
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glp.UseProgram(worldProg);
    Mat4 id = Mat4::identity();
    glp.UniformMatrix4fv(glp.GetUniformLocation(worldProg, "uMVP"), 1, GL_FALSE, vp.m);
    glp.UniformMatrix4fv(glp.GetUniformLocation(worldProg, "uModel"), 1, GL_FALSE, id.m);
    glp.Uniform3f(glp.GetUniformLocation(worldProg, "uCamPos"), 0, 0, 0);
    glp.Uniform3f(glp.GetUniformLocation(worldProg, "uFogCol"), th.clear[0], th.clear[1], th.clear[2]);
    glp.Uniform3f(glp.GetUniformLocation(worldProg, "uTint"), th.target[0], th.target[1], th.target[2]);
    glp.Uniform3f(glp.GetUniformLocation(worldProg, "uRimCol"), th.targetRim[0], th.targetRim[1], th.targetRim[2]);
    glp.Uniform1i(glp.GetUniformLocation(worldProg, "uLit"), 2);

    glp.BindVertexArray(worldVao);
    glp.BindBuffer(GL_ARRAY_BUFFER, worldVbo);
    glp.BufferData(GL_ARRAY_BUFFER, GLsizeiptr(triBatch.size() * sizeof(WorldVert)), triBatch.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(triBatch.size()));

    glp.BufferData(GL_ARRAY_BUFFER, GLsizeiptr(lineBatch.size() * sizeof(WorldVert)), lineBatch.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_LINES, 0, GLsizei(lineBatch.size()));

    if (now >= showAt) {
        Mat4 model = Mat4::mul(Mat4::translate(ball.p.x, ball.p.y, ball.p.z),
                               Mat4::scale(ball.r, ball.r, ball.r));
        Mat4 mvp = Mat4::mul(vp, model);
        glp.UniformMatrix4fv(glp.GetUniformLocation(worldProg, "uMVP"), 1, GL_FALSE, mvp.m);
        glp.UniformMatrix4fv(glp.GetUniformLocation(worldProg, "uModel"), 1, GL_FALSE, model.m);
        glp.Uniform1i(glp.GetUniformLocation(worldProg, "uLit"), 1);
        glp.BindVertexArray(sphereVao);
        glDrawArrays(GL_TRIANGLES, 0, sphereVerts);
    }
    glp.BindVertexArray(0);
}

static void drawWeaponViewmodel() {
    if (zoom) return;
    ensureModelLoaded(gi);
    const GLBModel& m = weaponModels[gi];
    if (!m.loaded) return;

    const Gun& g = guns[gi];
    float aspect = float(W) / float(H > 0 ? H : 1);
    Mat4 proj = Mat4::perspective(58.f * RAD, aspect, 0.03f, 10.f);

    float extX = m.maxB[0] - m.minB[0];
    float extY = m.maxB[1] - m.minB[1];
    float extZ = m.maxB[2] - m.minB[2];
    float maxExt = std::max({extX, extY, extZ, 0.001f});
    float cx = 0.5f * (m.minB[0] + m.maxB[0]);
    float cy = 0.5f * (m.minB[1] + m.maxB[1]);
    float cz = 0.5f * (m.minB[2] + m.maxB[2]);
    float sc = g.vmLen / (g.cat == 1 && gi == 2 ? maxExt * 0.72f : std::max(extZ, 0.001f));

    float age = float(now - lastShot);
    float kick = age < 0.11f ? sinf((1.f - age / 0.11f) * PI * 0.5f) : 0.f;
    float kickBack = kick * (g.cat == 4 ? 0.10f : g.cat == 1 ? 0.045f : 0.06f);
    float kickUp   = kick * (g.cat == 4 ? 0.08f : g.cat == 1 ? 0.09f  : 0.045f);

    float eqAge = float(now - equipAt);
    float eqDrop = eqAge < 0.28f ? powf(1.f - eqAge / 0.28f, 2.f) * 0.35f : 0.f;
    float eqRoll = eqAge < 0.28f ? powf(1.f - eqAge / 0.28f, 2.f) * 0.35f : 0.f;

    float relDrop = 0.f, relTilt = 0.f;
    if (reloadEnd > 0) {
        float t = 1.f - float((reloadEnd - now) / g.reload);
        float p = sinf(std::clamp(t, 0.f, 1.f) * PI);
        relDrop = p * 0.26f;
        relTilt = p * 0.65f;
    }

    float breathX = sinf(float(now) * 1.4f) * 0.004f;
    float breathY = cosf(float(now) * 2.1f) * 0.004f;
    float inspAge = float(now - inspectAt);
    float inspYaw = 0.f, inspPitch = 0.f, inspRoll = 0.f;
    if (inspAge >= 0.f && inspAge < 2.2f) {
        float p = inspAge / 2.2f;
        float e = sinf(p * PI);
        inspYaw   = e * -0.95f;
        inspPitch = sinf(p * PI * 2.f) * 0.16f;
        inspRoll  = e * -0.35f;
    }

    Mat4 norm = Mat4::mul(Mat4::rotY(PI),
                Mat4::mul(Mat4::scale(sc, sc, sc),
                          Mat4::translate(-cx, -cy, -cz)));

    Mat4 place = Mat4::translate(g.vmX + swayX + breathX,
                                 g.vmY + swayY + breathY - eqDrop - relDrop,
                                 g.vmZ + kickBack);
    place = Mat4::mul(place, Mat4::rotY(g.vmYaw + inspYaw));
    place = Mat4::mul(place, Mat4::rotX(kickUp + inspPitch));
    place = Mat4::mul(place, Mat4::rotZ(eqRoll - relTilt + inspRoll));

    Mat4 model = Mat4::mul(place, norm);
    Mat4 mvp = Mat4::mul(proj, model);

    float flash = age < 0.055f ? (1.f - age / 0.055f) : 0.f;
    float tipLocalZ = -(m.maxB[2] - cz) * sc;
    float fx = g.vmX + swayX;
    float fy = g.vmY + swayY + (m.maxB[1] - cy) * sc * 0.35f;
    float fz = g.vmZ + kickBack + tipLocalZ;

    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glp.UseProgram(vmProg);
    glp.UniformMatrix4fv(glp.GetUniformLocation(vmProg, "uMVP"), 1, GL_FALSE, mvp.m);
    glp.UniformMatrix4fv(glp.GetUniformLocation(vmProg, "uModel"), 1, GL_FALSE, model.m);
    glp.Uniform1f(glp.GetUniformLocation(vmProg, "uFlash"), flash);
    glp.Uniform3f(glp.GetUniformLocation(vmProg, "uFlashPos"), fx, fy, fz);

    for (const auto& sm : m.meshes) {
        glp.Uniform1i(glp.GetUniformLocation(vmProg, "uHasBase"), sm.baseColorTex ? 1 : 0);
        glp.Uniform1i(glp.GetUniformLocation(vmProg, "uHasNorm"), sm.normalTex ? 1 : 0);
        glp.Uniform1i(glp.GetUniformLocation(vmProg, "uHasMR"),   sm.mrTex ? 1 : 0);
        glp.Uniform4f(glp.GetUniformLocation(vmProg, "uBaseColor"),
                      sm.baseColor[0], sm.baseColor[1], sm.baseColor[2], sm.baseColor[3]);
        glp.Uniform1f(glp.GetUniformLocation(vmProg, "uMetallic"), sm.metallic);
        glp.Uniform1f(glp.GetUniformLocation(vmProg, "uRoughness"), sm.roughness);

        glp.ActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sm.baseColorTex ? sm.baseColorTex : whiteTex);
        glp.Uniform1i(glp.GetUniformLocation(vmProg, "uBaseTex"), 0);

        glp.ActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, sm.normalTex ? sm.normalTex : whiteTex);
        glp.Uniform1i(glp.GetUniformLocation(vmProg, "uNormTex"), 1);

        glp.ActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, sm.mrTex ? sm.mrTex : whiteTex);
        glp.Uniform1i(glp.GetUniformLocation(vmProg, "uMRTex"), 2);

        glp.BindVertexArray(sm.vao);
        glDrawElements(GL_TRIANGLES, sm.indexCount, GL_UNSIGNED_INT, nullptr);
    }
    glp.BindVertexArray(0);

    if (flash > 0.05f && fz < -0.05f) {
        float pf = (H / 2.f) / tanf(58.f * RAD / 2.f);
        float sx = W / 2.f + (fx / -fz) * pf;
        float sy = H / 2.f - (fy / -fz) * pf;
        uiCircle(sx, sy, (18.f + 36.f * flash) * (H / 720.f), 1.f, 0.92f, 0.55f, 0.85f * flash, 0.f);
        uiCircle(sx, sy, (9.f + 16.f * flash) * (H / 720.f), 1.f, 1.f, 0.85f, 0.95f * flash, 0.2f * flash);
    }
}

struct Rect {
    float x, y, w, h;
    bool hit(float px, float py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
};

struct MenuLayout {
    float s;
    Rect panel;
    Rect tabGame, tabCross;
    Rect modes[5];
    Rect gunsBtn[GUNS];
    Rect sensMinus, sensBar, sensPlus;
    Rect zoomMinus, zoomBar, zoomPlus;
    Rect distMinus, distPlus;
    Rect guideBtn, followBtn, resetBtn;
    Rect bgBtn[6];
    Rect chMinus[8], chBar[8], chPlus[8];
    Rect chPreview;
    Rect chSwatch[6];
    Rect chPreset[4];
    Rect chToggleDot, chToggleOutline, chToggleT, chToggleFollow;
    Rect resumeBtn, quitBtn;
};

static void drawCrosshairAt(float cx, float cy) {
    float r = chR / 255.f, g = chG / 255.f, b = chB / 255.f, a = chAlpha / 255.f;
    float t = std::max(1.f, chThick);
    float len = std::max(0.f, chSize);
    float gap = chGap;
    float ot = std::max(1.f, chOutlineThick);

    auto drawParts = [&](float pad, float cr, float cg, float cb, float ca) {
        if (len > 0.01f) {
            uiBox(cx - gap - len - pad, cy - t * 0.5f - pad, len + pad * 2.f, t + pad * 2.f, cr, cg, cb, ca);
            uiBox(cx + gap - pad, cy - t * 0.5f - pad, len + pad * 2.f, t + pad * 2.f, cr, cg, cb, ca);
            uiBox(cx - t * 0.5f - pad, cy + gap - pad, t + pad * 2.f, len + pad * 2.f, cr, cg, cb, ca);
            if (!chTStyle)
                uiBox(cx - t * 0.5f - pad, cy - gap - len - pad, t + pad * 2.f, len + pad * 2.f, cr, cg, cb, ca);
        }
        if (chDot) {
            float d = std::max(t, 2.f);
            uiBox(cx - d * 0.5f - pad, cy - d * 0.5f - pad, d + pad * 2.f, d + pad * 2.f, cr, cg, cb, ca);
        }
    };

    if (chOutline) drawParts(ot, 0.f, 0.f, 0.f, a);
    drawParts(0.f, r, g, b, a);
}

static void toPixelXY(float wx, float wy, float& px, float& py) {
    int winW = W, winH = H;
    SDL_GetWindowSize(win, &winW, &winH);
    px = winW > 0 ? wx * (float(W) / float(winW)) : wx;
    py = winH > 0 ? wy * (float(H) / float(winH)) : wy;
}

static void toggleMenu(bool open) {
    if (menuOpen == open) return;
    menuOpen = open;
    dragSlider = 0;
    if (menuOpen) {
        pauseRemNext   = nextShot  > now ? nextShot  - now : 0.0;
        pauseRemReload = reloadEnd > now ? reloadEnd - now : 0.0;
        pauseRemShow   = showAt    > now ? showAt    - now : 0.0;
        pauseAgeBorn   = now > born ? now - born : 0.0;
        SDL_SetWindowRelativeMouseMode(win, false);
        SDL_ShowCursor();
        int winW = W, winH = H;
        SDL_GetWindowSize(win, &winW, &winH);
        SDL_WarpMouseInWindow(win, winW * 0.5f, winH * 0.5f);
        mouseX = W * 0.5f;
        mouseY = H * 0.5f;
    } else {
        nextShot  = pauseRemNext   > 0.0 ? now + pauseRemNext   : 0.0;
        reloadEnd = pauseRemReload > 0.0 ? now + pauseRemReload : 0.0;
        showAt    = pauseRemShow   > 0.0 ? now + pauseRemShow   : now;
        born      = now - pauseAgeBorn;
        pauseRemNext = pauseRemReload = pauseRemShow = pauseAgeBorn = 0.0;
        SDL_SetWindowRelativeMouseMode(win, true);
    }
}

static MenuLayout buildMenuLayout() {
    MenuLayout L{};
    float s = std::clamp(std::min(W / 1280.f, H / 820.f), 0.70f, 1.32f);
    L.s = s;
    float pw = 880.f * s, ph = 672.f * s;
    float px = (W - pw) * 0.5f, py = (H - ph) * 0.5f;
    L.panel = {px, py, pw, ph};

    float pad = 28.f * s;
    float innerW = pw - pad * 2.f;

    L.tabCross = {px + pw - pad - 148.f * s, py + 18.f * s, 148.f * s, 36.f * s};
    L.tabGame  = {L.tabCross.x - 10.f * s - 106.f * s, py + 18.f * s, 106.f * s, 36.f * s};

    float modeY = py + 106.f * s;
    float gap = 10.f * s;
    float mw = (innerW - gap * 4.f) / 5.f;
    float mh = 38.f * s;
    for (int i = 0; i < 5; i++)
        L.modes[i] = {px + pad + i * (mw + gap), modeY, mw, mh};

    float gunY = modeY + 68.f * s;
    float rowH = 32.f * s;
    float rowGap = 7.f * s;
    float labelW = 92.f * s;
    float gx0 = px + pad + labelW;
    float gwAvail = innerW - labelW;
    int colCounts[6] = {0, 3, 3, 5, 1, 1};
    int rowIdx = 0;
    for (int cat = 1; cat <= 5; cat++) {
        int count = colCounts[cat];
        if (cat == 4 || cat == 5) {
            float halfW = (gwAvail - gap) * 0.5f;
            float rx = cat == 4 ? gx0 : gx0 + halfW + gap;
            float ry = gunY + 3 * (rowH + rowGap);
            for (int i = 0; i < GUNS; i++)
                if (guns[i].cat == cat) L.gunsBtn[i] = {rx, ry, halfW, rowH};
            continue;
        }
        float bw = (gwAvail - gap * (count - 1)) / float(count);
        float ry = gunY + rowIdx * (rowH + rowGap);
        int c = 0;
        for (int i = 0; i < GUNS; i++) {
            if (guns[i].cat == cat) {
                L.gunsBtn[i] = {gx0 + c * (bw + gap), ry, bw, rowH};
                c++;
            }
        }
        rowIdx++;
    }

    float setY = gunY + 4 * (rowH + rowGap) + 32.f * s;
    float ctrlH = 32.f * s;
    float sq = 32.f * s;
    float barX = px + pad + 160.f * s;
    float barW = 210.f * s;

    L.sensMinus = {barX, setY, sq, ctrlH};
    L.sensBar   = {barX + sq + 8.f * s, setY + 6.f * s, barW, ctrlH - 12.f * s};
    L.sensPlus  = {barX + sq + 16.f * s + barW, setY, sq, ctrlH};

    float setY2 = setY + 42.f * s;
    L.zoomMinus = {barX, setY2, sq, ctrlH};
    L.zoomBar   = {barX + sq + 8.f * s, setY2 + 6.f * s, barW, ctrlH - 12.f * s};
    L.zoomPlus  = {barX + sq + 16.f * s + barW, setY2, sq, ctrlH};

    float setY3 = setY2 + 42.f * s;
    L.distMinus = {barX, setY3, sq, ctrlH};
    L.distPlus  = {barX + sq + 100.f * s, setY3, sq, ctrlH};
    L.guideBtn  = {px + pad + 560.f * s, setY, 84.f * s, ctrlH};
    L.followBtn = {px + pad + 560.f * s, setY2, 84.f * s, ctrlH};
    L.resetBtn  = {px + pad + 560.f * s, setY3, 240.f * s, ctrlH};

    float bgY = setY3 + ctrlH + 38.f * s;
    float bgGap = 10.f * s;
    float bgW = (innerW - bgGap * 5.f) / 6.f;
    for (int i = 0; i < 6; i++)
        L.bgBtn[i] = {px + pad + i * (bgW + bgGap), bgY, bgW, 40.f * s};

    float chY0 = py + 98.f * s;
    float chStep = 50.f * s;
    float chSq = 32.f * s;
    float chBarX = px + pad + 132.f * s;
    float chBarW = 240.f * s;
    for (int i = 0; i < 8; i++) {
        float ry = chY0 + i * chStep;
        L.chMinus[i] = {chBarX, ry, chSq, chSq};
        L.chBar[i]   = {chBarX + chSq + 8.f * s, ry + 6.f * s, chBarW, chSq - 12.f * s};
        L.chPlus[i]  = {chBarX + chSq + 16.f * s + chBarW, ry, chSq, chSq};
    }

    float rx = px + pad + 520.f * s;
    float rw = innerW - 520.f * s;
    L.chPreview = {rx, chY0, rw, 178.f * s};

    float swY = L.chPreview.y + L.chPreview.h + 18.f * s;
    float swGap = 8.f * s;
    float swW = (rw - swGap * 5.f) / 6.f;
    for (int i = 0; i < 6; i++)
        L.chSwatch[i] = {rx + i * (swW + swGap), swY, swW, 28.f * s};

    float prY = swY + 52.f * s;
    float prW = (rw - swGap) * 0.5f;
    float prH = 34.f * s;
    L.chPreset[0] = {rx, prY, prW, prH};
    L.chPreset[1] = {rx + prW + swGap, prY, prW, prH};
    L.chPreset[2] = {rx, prY + prH + swGap, prW, prH};
    L.chPreset[3] = {rx + prW + swGap, prY + prH + swGap, prW, prH};

    float tgY = prY + 2 * (prH + swGap) + 24.f * s;
    L.chToggleDot     = {rx, tgY, prW, prH};
    L.chToggleOutline = {rx + prW + swGap, tgY, prW, prH};
    L.chToggleT       = {rx, tgY + prH + swGap, prW, prH};
    L.chToggleFollow  = {rx + prW + swGap, tgY + prH + swGap, prW, prH};

    float footY = py + ph - 72.f * s;
    float fbW = 200.f * s, fbH = 44.f * s;
    L.resumeBtn = {px + pw - pad - fbW * 2.f - 14.f * s, footY, fbW, fbH};
    L.quitBtn   = {px + pw - pad - fbW, footY, fbW, fbH};
    return L;
}

struct ChSliderSpec { const char* label; float* val; float mn, mx, step; bool isInt; float r, g, b; };
static void getCrosshairSliders(ChSliderSpec out[8]) {
    static float rF, gF, bF;
    rF = float(chR); gF = float(chG); bF = float(chB);
    out[0] = {"SIZE",      &chSize,         0.f,  24.f, 1.f,  false, 0.f, 0.85f, 1.f};
    out[1] = {"THICKNESS", &chThick,        1.f,  10.f, 0.5f, false, 0.f, 0.85f, 1.f};
    out[2] = {"GAP",       &chGap,         -6.f,  20.f, 1.f,  false, 0.f, 0.85f, 1.f};
    out[3] = {"OUTLINE",   &chOutlineThick, 1.f,   5.f, 0.5f, false, 0.f, 0.85f, 1.f};
    out[4] = {"ALPHA",     &chAlpha,       40.f, 255.f, 15.f, true,  0.f, 0.85f, 1.f};
    out[5] = {"RED",       &rF,             0.f, 255.f, 15.f, true,  1.f, 0.25f, 0.25f};
    out[6] = {"GREEN",     &gF,             0.f, 255.f, 15.f, true,  0.2f, 0.95f, 0.35f};
    out[7] = {"BLUE",      &bF,             0.f, 255.f, 15.f, true,  0.25f, 0.55f, 1.f};
}

static void syncChRGBFromIdx(int idx, float v) {
    int iv = std::clamp(int(std::round(v)), 0, 255);
    if (idx == 5) chR = iv;
    else if (idx == 6) chG = iv;
    else if (idx == 7) chB = iv;
}

static void applySlider(const MenuLayout& L, float px) {
    if (dragSlider == 1) {
        float t = std::clamp((px - L.sensBar.x) / L.sensBar.w, 0.f, 1.f);
        sens = std::round((0.1f + t * 4.9f) * 20.f) / 20.f;
    } else if (dragSlider == 2) {
        float t = std::clamp((px - L.zoomBar.x) / L.zoomBar.w, 0.f, 1.f);
        zoomRatio = std::round((0.5f + t * 1.5f) * 20.f) / 20.f;
    } else if (dragSlider >= 10 && dragSlider <= 17) {
        int i = dragSlider - 10;
        ChSliderSpec sp[8]; getCrosshairSliders(sp);
        float t = std::clamp((px - L.chBar[i].x) / L.chBar[i].w, 0.f, 1.f);
        float raw = sp[i].mn + t * (sp[i].mx - sp[i].mn);
        float snapped = std::clamp(std::round(raw / sp[i].step) * sp[i].step, sp[i].mn, sp[i].mx);
        if (i >= 5) syncChRGBFromIdx(i, snapped);
        else *sp[i].val = snapped;
    }
}

static void applyCrosshairPreset(int id) {
    if (id == 0) {
        chSize = 6.f; chThick = 2.f; chGap = 3.f; chDot = false; chOutline = false; chOutlineThick = 1.f; chTStyle = false;
        chR = 25; chG = 255; chB = 90; chAlpha = 255.f;
    } else if (id == 1) {
        chSize = 0.f; chThick = 4.f; chGap = 0.f; chDot = true; chOutline = true; chOutlineThick = 1.5f; chTStyle = false;
        chR = 25; chG = 255; chB = 90; chAlpha = 255.f;
    } else if (id == 2) {
        chSize = 6.f; chThick = 2.f; chGap = 2.f; chDot = false; chOutline = true; chOutlineThick = 1.f; chTStyle = true;
        chR = 0; chG = 230; chB = 255; chAlpha = 255.f;
    } else if (id == 3) {
        chSize = 14.f; chThick = 4.f; chGap = 4.f; chDot = true; chOutline = true; chOutlineThick = 1.5f; chTStyle = false;
        chR = 255; chG = 230; chB = 40; chAlpha = 255.f;
    }
}

static void handleMenuClick(float px, float py) {
    MenuLayout L = buildMenuLayout();
    if (L.tabGame.hit(px, py))  { menuTab = 0; dragSlider = 0; blip(760, 0.03f, 0.1f); return; }
    if (L.tabCross.hit(px, py)) { menuTab = 1; dragSlider = 0; blip(820, 0.03f, 0.1f); return; }
    if (L.resumeBtn.hit(px, py)) { toggleMenu(false); return; }
    if (L.quitBtn.hit(px, py))   { runApp = false; return; }

    if (menuTab == 0) {
        for (int i = 0; i < 5; i++) {
            if (L.modes[i].hit(px, py)) { setMode(i); blip(900, 0.04f, 0.12f); return; }
        }
        for (int i = 0; i < GUNS; i++) {
            if (L.gunsBtn[i].hit(px, py)) { equip(i); blip(700, 0.04f, 0.12f); return; }
        }
        if (L.sensMinus.hit(px, py)) { sens = std::max(0.05f, sens - 0.05f); return; }
        if (L.sensPlus.hit(px, py))  { sens = std::min(5.0f,  sens + 0.05f); return; }
        if (L.sensBar.hit(px, py))   { dragSlider = 1; applySlider(L, px); return; }
        if (L.zoomMinus.hit(px, py)) { zoomRatio = std::max(0.25f, zoomRatio - 0.05f); return; }
        if (L.zoomPlus.hit(px, py))  { zoomRatio = std::min(2.5f,  zoomRatio + 0.05f); return; }
        if (L.zoomBar.hit(px, py))   { dragSlider = 2; applySlider(L, px); return; }
        if (L.distMinus.hit(px, py)) { sprayDist = std::max(200.f,  sprayDist - 100.f); holes.clear(); if (mode == SPRAY) spawn(); return; }
        if (L.distPlus.hit(px, py))  { sprayDist = std::min(1500.f, sprayDist + 100.f); holes.clear(); if (mode == SPRAY) spawn(); return; }
        if (L.guideBtn.hit(px, py))  { guide = !guide; blip(800, 0.04f, 0.1f); return; }
        if (L.followBtn.hit(px, py)) { followRecoil = !followRecoil; blip(850, 0.04f, 0.1f); return; }
        if (L.resetBtn.hit(px, py))  { hits = shots = kills = missed = 0; reactSum = 0; holes.clear(); spawn(); blip(600, 0.05f, 0.15f); return; }
        for (int i = 0; i < BG_COUNT; i++) {
            if (L.bgBtn[i].hit(px, py)) { bgStyle = i; blip(880, 0.04f, 0.12f); return; }
        }
    } else {
        ChSliderSpec sp[8]; getCrosshairSliders(sp);
        for (int i = 0; i < 8; i++) {
            if (L.chMinus[i].hit(px, py)) {
                float nv = std::max(sp[i].mn, *sp[i].val - sp[i].step);
                if (i >= 5) syncChRGBFromIdx(i, nv); else *sp[i].val = nv;
                return;
            }
            if (L.chPlus[i].hit(px, py)) {
                float nv = std::min(sp[i].mx, *sp[i].val + sp[i].step);
                if (i >= 5) syncChRGBFromIdx(i, nv); else *sp[i].val = nv;
                return;
            }
            if (L.chBar[i].hit(px, py)) {
                dragSlider = 10 + i;
                applySlider(L, px);
                return;
            }
        }
        static const int swatches[6][3] = {
            {25,255,90}, {0,230,255}, {255,50,55}, {255,230,40}, {255,255,255}, {255,60,220}
        };
        for (int i = 0; i < 6; i++) {
            if (L.chSwatch[i].hit(px, py)) {
                chR = swatches[i][0]; chG = swatches[i][1]; chB = swatches[i][2];
                blip(920, 0.03f, 0.1f);
                return;
            }
        }
        for (int i = 0; i < 4; i++) {
            if (L.chPreset[i].hit(px, py)) { applyCrosshairPreset(i); blip(880, 0.04f, 0.1f); return; }
        }
        if (L.chToggleDot.hit(px, py))     { chDot = !chDot; blip(800, 0.03f, 0.1f); return; }
        if (L.chToggleOutline.hit(px, py)) { chOutline = !chOutline; blip(800, 0.03f, 0.1f); return; }
        if (L.chToggleT.hit(px, py))       { chTStyle = !chTStyle; blip(800, 0.03f, 0.1f); return; }
        if (L.chToggleFollow.hit(px, py))  { followRecoil = !followRecoil; blip(850, 0.03f, 0.1f); return; }
    }
}

static void drawButton(const Rect& r, const char* label, float ts, bool active, bool hover, bool danger = false) {
    if (active) {
        uiBox(r.x, r.y, r.w, r.h, 0.0f, 0.68f, 0.86f, 0.92f);
        uiBox(r.x, r.y + r.h - 2.f, r.w, 2.f, 0.55f, 0.96f, 1.f, 1.f);
    } else if (danger) {
        uiBox(r.x, r.y, r.w, r.h, hover ? 0.65f : 0.35f, hover ? 0.14f : 0.08f, hover ? 0.16f : 0.10f, 0.90f);
        uiBox(r.x, r.y + r.h - 2.f, r.w, 2.f, 0.95f, 0.30f, 0.32f, 0.95f);
    } else {
        uiBox(r.x, r.y, r.w, r.h, hover ? 0.14f : 0.07f, hover ? 0.21f : 0.10f, hover ? 0.28f : 0.15f, 0.92f);
        float br = hover ? 0.0f : 0.22f, bg = hover ? 0.85f : 0.32f, bb = hover ? 1.f : 0.42f;
        uiBox(r.x, r.y, r.w, 1.5f, br, bg, bb, 0.7f);
        uiBox(r.x, r.y + r.h - 1.5f, r.w, 1.5f, br, bg, bb, 0.7f);
        uiBox(r.x, r.y, 1.5f, r.h, br, bg, bb, 0.7f);
        uiBox(r.x + r.w - 1.5f, r.y, 1.5f, r.h, br, bg, bb, 0.7f);
    }
    float tr = active ? 0.03f : 0.93f, tg = active ? 0.05f : 0.96f, tb = active ? 0.08f : 1.0f;
    uiText(r.x + (r.w - textWidth(label, ts)) * 0.5f, r.y + (r.h - 7.f * ts) * 0.5f, label, ts, tr, tg, tb);
}

static void drawMenu() {
    MenuLayout L = buildMenuLayout();
    float s = L.s;
    uiBox(0, 0, float(W), float(H), 0.01f, 0.02f, 0.04f, 0.62f);

    uiBox(L.panel.x, L.panel.y, L.panel.w, L.panel.h, 0.035f, 0.05f, 0.085f, 0.94f);
    uiBox(L.panel.x, L.panel.y, L.panel.w, 4.f * s, 0.0f, 0.85f, 1.0f, 1.0f);

    float pad = 28.f * s;
    float px = L.panel.x, py = L.panel.y;
    uiText(px + pad, py + 24.f * s, "AIMTRAINER MENU", 3.2f * s, 0.95f, 0.98f, 1.0f);
    drawButton(L.tabGame,  "GAME",      1.8f * s, menuTab == 0, L.tabGame.hit(mouseX, mouseY));
    drawButton(L.tabCross, "CROSSHAIR", 1.8f * s, menuTab == 1, L.tabCross.hit(mouseX, mouseY));
    uiBox(px + pad, py + 66.f * s, L.panel.w - pad * 2.f, 1.5f, 0.2f, 0.35f, 0.45f, 0.6f);

    if (menuTab == 0) {
        uiText(px + pad, L.modes[0].y - 22.f * s, "MODE", 1.8f * s, 0.58f, 0.72f, 0.84f);
        for (int i = 0; i < 5; i++)
            drawButton(L.modes[i], modeNames[i], 1.75f * s, mode == i, L.modes[i].hit(mouseX, mouseY));

        uiText(px + pad, L.gunsBtn[0].y - 22.f * s, "WEAPONS (3D MODELS)", 1.8f * s, 0.58f, 0.72f, 0.84f);
        const char* rowLabels[4] = {"PISTOL", "SMG", "RIFLE", "SNIP / HVY"};
        for (int r = 0; r < 4; r++) {
            float ly = L.gunsBtn[0].y + r * (34.f * s + 8.f * s) + 10.f * s;
            uiText(px + pad, ly, rowLabels[r], 1.45f * s, 0.48f, 0.60f, 0.72f);
        }
        for (int i = 0; i < GUNS; i++)
            drawButton(L.gunsBtn[i], guns[i].name, 1.45f * s, gi == i, L.gunsBtn[i].hit(mouseX, mouseY));

        uiText(px + pad, L.sensMinus.y - 24.f * s, "SETTINGS", 1.8f * s, 0.58f, 0.72f, 0.84f);
        char buf[64];

        uiText(px + pad, L.sensMinus.y + 10.f * s, "SENSITIVITY", 1.6f * s, 0.86f, 0.90f, 0.95f);
        drawButton(L.sensMinus, "-", 2.f * s, false, L.sensMinus.hit(mouseX, mouseY));
        uiBox(L.sensBar.x, L.sensBar.y, L.sensBar.w, L.sensBar.h, 0.08f, 0.12f, 0.18f, 0.95f);
        float st = std::clamp((sens - 0.1f) / 4.9f, 0.f, 1.f);
        uiBox(L.sensBar.x, L.sensBar.y, L.sensBar.w * st, L.sensBar.h, 0.0f, 0.82f, 1.0f, 0.95f);
        uiBox(L.sensBar.x + L.sensBar.w * st - 4.f * s, L.sensBar.y - 3.f * s, 8.f * s, L.sensBar.h + 6.f * s, 1, 1, 1, 1);
        drawButton(L.sensPlus, "+", 2.f * s, false, L.sensPlus.hit(mouseX, mouseY));
        std::snprintf(buf, sizeof buf, "%.2f", sens);
        uiText(L.sensPlus.x + L.sensPlus.w + 14.f * s, L.sensMinus.y + 10.f * s, buf, 1.8f * s, 0.0f, 0.88f, 1.0f);

        uiText(px + pad, L.zoomMinus.y + 10.f * s, "ZOOM RATIO", 1.6f * s, 0.86f, 0.90f, 0.95f);
        drawButton(L.zoomMinus, "-", 2.f * s, false, L.zoomMinus.hit(mouseX, mouseY));
        uiBox(L.zoomBar.x, L.zoomBar.y, L.zoomBar.w, L.zoomBar.h, 0.08f, 0.12f, 0.18f, 0.95f);
        float zt = std::clamp((zoomRatio - 0.5f) / 1.5f, 0.f, 1.f);
        uiBox(L.zoomBar.x, L.zoomBar.y, L.zoomBar.w * zt, L.zoomBar.h, 0.0f, 0.82f, 1.0f, 0.95f);
        uiBox(L.zoomBar.x + L.zoomBar.w * zt - 4.f * s, L.zoomBar.y - 3.f * s, 8.f * s, L.zoomBar.h + 6.f * s, 1, 1, 1, 1);
        drawButton(L.zoomPlus, "+", 2.f * s, false, L.zoomPlus.hit(mouseX, mouseY));
        std::snprintf(buf, sizeof buf, "%.2f", zoomRatio);
        uiText(L.zoomPlus.x + L.zoomPlus.w + 14.f * s, L.zoomMinus.y + 10.f * s, buf, 1.8f * s, 0.0f, 0.88f, 1.0f);

        uiText(px + pad, L.distMinus.y + 10.f * s, "SPRAY DIST", 1.6f * s, 0.86f, 0.90f, 0.95f);
        drawButton(L.distMinus, "-", 2.f * s, false, L.distMinus.hit(mouseX, mouseY));
        std::snprintf(buf, sizeof buf, "%.0f", sprayDist);
        uiText(L.distMinus.x + L.distMinus.w + 18.f * s, L.distMinus.y + 10.f * s, buf, 1.8f * s, 0.95f, 0.97f, 1.0f);
        drawButton(L.distPlus, "+", 2.f * s, false, L.distPlus.hit(mouseX, mouseY));

        uiText(L.guideBtn.x + L.guideBtn.w + 14.f * s, L.guideBtn.y + 10.f * s, "SPRAY GUIDE", 1.5f * s, 0.82f, 0.88f, 0.95f);
        drawButton(L.guideBtn, guide ? "ON" : "OFF", 1.6f * s, guide, L.guideBtn.hit(mouseX, mouseY));
        uiText(L.followBtn.x + L.followBtn.w + 14.f * s, L.followBtn.y + 10.f * s, "FOLLOW RECOIL", 1.5f * s, 0.82f, 0.88f, 0.95f);
        drawButton(L.followBtn, followRecoil ? "ON" : "OFF", 1.6f * s, followRecoil, L.followBtn.hit(mouseX, mouseY));
        drawButton(L.resetBtn, "RESET STATS", 1.6f * s, false, L.resetBtn.hit(mouseX, mouseY));

        uiText(px + pad, L.bgBtn[0].y - 22.f * s, "BACKGROUND", 1.6f * s, 0.58f, 0.72f, 0.84f);
        for (int i = 0; i < BG_COUNT; i++) {
            const Rect& br = L.bgBtn[i];
            const BgTheme& th = bgThemes[i];
            bool active = (bgStyle == i);
            bool hover = br.hit(mouseX, mouseY);
            uiBox(br.x, br.y, br.w, br.h, th.back[0], th.back[1], th.back[2], 0.96f);
            uiBox(br.x, br.y + br.h - 6.f * s, br.w, 6.f * s, th.target[0], th.target[1], th.target[2], 1.f);
            float bdrR = active ? 0.0f : (hover ? 0.7f : 0.35f);
            float bdrG = active ? 0.88f : (hover ? 0.85f : 0.42f);
            float bdrB = active ? 1.0f : (hover ? 1.0f : 0.50f);
            float bt = active ? 2.5f : 1.5f;
            uiBox(br.x, br.y, br.w, bt, bdrR, bdrG, bdrB, 1.f);
            uiBox(br.x, br.y + br.h - bt, br.w, bt, bdrR, bdrG, bdrB, 1.f);
            uiBox(br.x, br.y, bt, br.h, bdrR, bdrG, bdrB, 1.f);
            uiBox(br.x + br.w - bt, br.y, bt, br.h, bdrR, bdrG, bdrB, 1.f);
            bool lightBg = (th.back[0] + th.back[1] + th.back[2]) > 1.3f;
            float tr = lightBg ? 0.06f : 0.96f, tg = lightBg ? 0.08f : 0.98f, tb = lightBg ? 0.12f : 1.0f;
            uiText(br.x + (br.w - textWidth(th.name, 1.45f * s)) * 0.5f,
                   br.y + (br.h - 6.f * s - 7.f * 1.45f * s) * 0.5f,
                   th.name, 1.45f * s, tr, tg, tb);
        }
    } else {
        ChSliderSpec sp[8]; getCrosshairSliders(sp);
        char buf[64];
        uiText(px + pad, L.chMinus[0].y - 20.f * s, "CROSSHAIR STYLE & COLOR", 1.6f * s, 0.58f, 0.72f, 0.84f);
        for (int i = 0; i < 8; i++) {
            uiText(px + pad, L.chMinus[i].y + 10.f * s, sp[i].label, 1.55f * s, 0.86f, 0.90f, 0.95f);
            drawButton(L.chMinus[i], "-", 1.9f * s, false, L.chMinus[i].hit(mouseX, mouseY));
            uiBox(L.chBar[i].x, L.chBar[i].y, L.chBar[i].w, L.chBar[i].h, 0.08f, 0.12f, 0.18f, 0.95f);
            float t = std::clamp((*sp[i].val - sp[i].mn) / (sp[i].mx - sp[i].mn), 0.f, 1.f);
            uiBox(L.chBar[i].x, L.chBar[i].y, L.chBar[i].w * t, L.chBar[i].h, sp[i].r, sp[i].g, sp[i].b, 0.95f);
            uiBox(L.chBar[i].x + L.chBar[i].w * t - 4.f * s, L.chBar[i].y - 3.f * s, 8.f * s, L.chBar[i].h + 6.f * s, 1, 1, 1, 1);
            drawButton(L.chPlus[i], "+", 1.9f * s, false, L.chPlus[i].hit(mouseX, mouseY));
            if (sp[i].isInt) std::snprintf(buf, sizeof buf, "%.0f", *sp[i].val);
            else std::snprintf(buf, sizeof buf, "%.1f", *sp[i].val);
            uiText(L.chPlus[i].x + L.chPlus[i].w + 12.f * s, L.chMinus[i].y + 10.f * s, buf, 1.65f * s, 0.95f, 0.97f, 1.0f);
        }

        const BgTheme& pth = bgThemes[std::clamp(bgStyle, 0, BG_COUNT - 1)];
        const Rect& pv = L.chPreview;
        uiText(pv.x, pv.y - 20.f * s, "LIVE PREVIEW", 1.6f * s, 0.58f, 0.72f, 0.84f);
        uiBox(pv.x, pv.y, pv.w, pv.h, pth.back[0], pth.back[1], pth.back[2], 1.0f);
        for (int gx = 1; gx < 6; gx++)
            uiBox(pv.x + pv.w * gx / 6.f, pv.y, 1.f, pv.h, pth.gridWall[0], pth.gridWall[1], pth.gridWall[2], pth.gridWall[3]);
        for (int gy = 1; gy < 4; gy++)
            uiBox(pv.x, pv.y + pv.h * gy / 4.f, pv.w, 1.f, pth.gridWall[0], pth.gridWall[1], pth.gridWall[2], pth.gridWall[3]);
        float pcx = pv.x + pv.w * 0.5f, pcy = pv.y + pv.h * 0.5f;
        uiCircle(pcx, pcy, 22.f * s, pth.targetRim[0], pth.targetRim[1], pth.targetRim[2], 0.30f, 0.0f);
        drawCrosshairAt(pcx, pcy);
        uiBox(pv.x, pv.y, pv.w, 1.5f, 0.0f, 0.82f, 1.0f, 0.6f);
        uiBox(pv.x, pv.y + pv.h - 1.5f, pv.w, 1.5f, 0.0f, 0.82f, 1.0f, 0.6f);
        uiBox(pv.x, pv.y, 1.5f, pv.h, 0.0f, 0.82f, 1.0f, 0.6f);
        uiBox(pv.x + pv.w - 1.5f, pv.y, 1.5f, pv.h, 0.0f, 0.82f, 1.0f, 0.6f);

        static const int swatches[6][3] = {
            {25,255,90}, {0,230,255}, {255,50,55}, {255,230,40}, {255,255,255}, {255,60,220}
        };
        for (int i = 0; i < 6; i++) {
            const Rect& sw = L.chSwatch[i];
            uiBox(sw.x, sw.y, sw.w, sw.h, swatches[i][0]/255.f, swatches[i][1]/255.f, swatches[i][2]/255.f, 1.f);
            bool sel = (chR == swatches[i][0] && chG == swatches[i][1] && chB == swatches[i][2]);
            if (sel || sw.hit(mouseX, mouseY)) {
                uiBox(sw.x - 2, sw.y - 2, sw.w + 4, 2.f, 1, 1, 1, 1);
                uiBox(sw.x - 2, sw.y + sw.h, sw.w + 4, 2.f, 1, 1, 1, 1);
                uiBox(sw.x - 2, sw.y - 2, 2.f, sw.h + 4, 1, 1, 1, 1);
                uiBox(sw.x + sw.w, sw.y - 2, 2.f, sw.h + 4, 1, 1, 1, 1);
            }
        }

        uiText(pv.x, L.chPreset[0].y - 18.f * s, "PRESETS", 1.4f * s, 0.58f, 0.72f, 0.84f);
        static const char* pNames[4] = {"CLASSIC", "DOT", "T-STYLE", "BIG"};
        for (int i = 0; i < 4; i++)
            drawButton(L.chPreset[i], pNames[i], 1.45f * s, false, L.chPreset[i].hit(mouseX, mouseY));

        uiText(pv.x, L.chToggleDot.y - 18.f * s, "OPTIONS", 1.4f * s, 0.58f, 0.72f, 0.84f);
        drawButton(L.chToggleDot,     chDot        ? "DOT: ON"     : "DOT: OFF",     1.3f * s, chDot,        L.chToggleDot.hit(mouseX, mouseY));
        drawButton(L.chToggleOutline, chOutline    ? "OUTLINE: ON" : "OUTLINE: OFF", 1.3f * s, chOutline,    L.chToggleOutline.hit(mouseX, mouseY));
        drawButton(L.chToggleT,       chTStyle     ? "T-STYLE: ON" : "T-STYLE: OFF", 1.3f * s, chTStyle,     L.chToggleT.hit(mouseX, mouseY));
        drawButton(L.chToggleFollow,  followRecoil ? "RECOIL: ON"  : "RECOIL: OFF",  1.3f * s, followRecoil, L.chToggleFollow.hit(mouseX, mouseY));
    }

    uiBox(px + pad, L.resumeBtn.y - 18.f * s, L.panel.w - pad * 2.f, 1.5f, 0.2f, 0.35f, 0.45f, 0.6f);
    uiText(px + pad, L.resumeBtn.y + 16.f * s, "ESC TO RESUME", 1.5f * s, 0.50f, 0.60f, 0.72f);
    drawButton(L.resumeBtn, "RESUME", 2.0f * s, true, L.resumeBtn.hit(mouseX, mouseY));
    drawButton(L.quitBtn, "QUIT", 2.0f * s, false, L.quitBtn.hit(mouseX, mouseY), true);
}

static void draw() {
    const BgTheme& th = bgThemes[std::clamp(bgStyle, 0, BG_COUNT - 1)];
    glViewport(0, 0, W, H);
    glClearColor(th.clear[0], th.clear[1], th.clear[2], 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float aspect = float(W) / float(H > 0 ? H : 1);
    Mat4 proj = Mat4::perspective(vfov() * RAD, aspect, 1.f, 4000.f);
    Mat4 vp = Mat4::mul(proj, worldViewMatrix());

    drawRoomAndWalls(vp);

    float sx, sy;
    bool ballVisible = now >= showAt && (mode != HOLD || fabsf(atan2f(ball.p.x, ball.p.z)) < 8 * RAD);
    if (ballVisible && project(ball.p, sx, sy)) {
        float dist = sqrtf(ball.p.x*ball.p.x + ball.p.y*ball.p.y + ball.p.z*ball.p.z);
        float rr = ball.r / dist * focal();
        uiCircle(sx, sy, rr * 1.45f, th.targetRim[0], th.targetRim[1], th.targetRim[2], 0.25f, 0.f);
    }
    for (V h : holes) {
        if (project(h, sx, sy)) {
            uiCircle(sx, sy, 4.5f, 1.f, 0.6f, 0.1f, 0.85f);
            uiCircle(sx, sy, 2.5f, 0.f, 0.f, 0.f, 1.f);
        }
    }
    if (mode == SPRAY && guide && guns[gi].pellets == 1) {
        int total = custom.empty() ? int(getWeaponRecoilTable(guns[gi].name).size()) : int(custom.size());
        int showN = std::min(total, std::max(guns[gi].mag, 1));
        float prevX = 0, prevY = 0;
        bool hasPrev = false;
        for (int i = 0; i < showN; i++) {
            SDL_FPoint oi = recoil(i);
            SDL_FPoint pi = i > 0 ? recoil(i - 1) : SDL_FPoint{0.f, 0.f};
            V d = dirOf(-oi.x + pi.x * CS2_VIEW_RECOIL_TRACKING,
                        -oi.y + pi.y * CS2_VIEW_RECOIL_TRACKING);
            float gx = 0, gy = 0;
            if (project({d.x*sprayDist, d.y*sprayDist, d.z*sprayDist}, gx, gy)) {
                if (hasPrev) uiLine(prevX, prevY, gx, gy, 1.8f, 1.f, 0.25f, 0.25f, i < shot ? 0.14f : 0.30f);
                prevX = gx; prevY = gy; hasPrev = true;
            } else {
                hasPrev = false;
            }
        }
        SDL_FPoint o = recoil(shot);
        V d = dirOf(-o.x + punchX * CS2_VIEW_RECOIL_TRACKING,
                    -o.y + punchY * CS2_VIEW_RECOIL_TRACKING);
        if (project({d.x*sprayDist, d.y*sprayDist, d.z*sprayDist}, sx, sy)) {
            uiCircle(sx, sy, 11.f, 1.f, 0.2f, 0.2f, 0.28f, 0.f);
            uiCircle(sx, sy, 6.5f, 1.f, 0.22f, 0.22f, 0.96f, 0.55f);
            uiCircle(sx, sy, 2.5f, 1.f, 0.95f, 0.95f, 1.f);
        }
    }
    flushUI();

    drawWeaponViewmodel();

    float cx = W / 2.f, cy = H / 2.f;
    float chx = cx, chy = cy;
    if (followRecoil) {
        SDL_FPoint o = recoil(shot);
        V bd = dirOf(yaw + o.x, pitch + o.y);
        float bx = cx, by = cy;
        if (project({bd.x*sprayDist, bd.y*sprayDist, bd.z*sprayDist}, bx, by)) {
            chx = bx;
            chy = by;
        }
    }
    if (!menuOpen) {
        if (zoom) {
            float R = H * 0.48f;
            const int seg = 64;
            for (int i = 0; i < seg; i++) {
                float a = i * 2.f * PI / seg, b = (i + 1) * 2.f * PI / seg;
                float x0 = cx + cosf(a)*R, y0 = cy + sinf(a)*R;
                float x1 = cx + cosf(b)*R, y1 = cy + sinf(b)*R;
                float x2 = cx + cosf(b)*W, y2 = cy + sinf(b)*W;
                float x3 = cx + cosf(a)*W, y3 = cy + sinf(a)*W;
                uiTri(x0,y0, x1,y1, x2,y2, 0,0,0,1, 0,0,0,1, 0,0,0,1);
                uiTri(x0,y0, x2,y2, x3,y3, 0,0,0,1, 0,0,0,1, 0,0,0,1);
            }
            uiBox(cx - R, cy - 1, R * 2, 2, 0, 0, 0, 1);
            uiBox(cx - 1, cy - R, 2, R * 2, 0, 0, 0, 1);
        } else if (guns[gi].cat != 4) {
            drawCrosshairAt(chx, chy);
        }

        if (now - hitAt < 0.12) {
            for (int i = -1; i <= 1; i += 2)
                for (int j = -1; j <= 1; j += 2)
                    uiLine(chx + i*8, chy + j*8, chx + i*18, chy + j*18, 2.f, 1.f, 1.f, 1.f, 1.f);
        }
    }

    char s[256];
    uiBox(cx - 280, 12, 560, 68, 0.02f, 0.03f, 0.05f, 0.68f);
    uiBox(cx - 280, 80, 560, 3, 0.f, 0.85f, 1.f, 1.f);
    std::snprintf(s, sizeof s, "%s", modeNames[mode]);
    uiText(cx - textWidth(s, 2.5f) * 0.5f, 22, s, 2.5f, 0.f, 0.88f, 1.f);
    std::snprintf(s, sizeof s, "ACC %.0f%%   KILLS %d   MISS %d   %.0fMS",
                  shots ? 100.f*hits/shots : 0.f, kills, missed, kills ? 1000*reactSum/kills : 0.f);
    uiText(cx - textWidth(s, 2.f) * 0.5f, 52, s, 2.f, 0.90f, 0.93f, 0.97f);

    uiBox(W - 350.f, H - 118.f, 330.f, 94.f, 0.02f, 0.03f, 0.05f, 0.72f);
    uiBox(W - 350.f, H - 118.f, 4.f, 94.f, 0.f, 0.85f, 1.f, 1.f);
    uiText(W - 332.f, H - 104.f, guns[gi].name, 2.5f, 0.95f, 0.97f, 1.f);
    std::snprintf(s, sizeof s, "%s  %d/%d", catNames[guns[gi].cat], gi + 1, GUNS);
    uiText(W - 332.f, H - 80.f, s, 1.5f, 0.f, 0.85f, 1.f);
    std::snprintf(s, sizeof s, reloadEnd > 0 ? "RELOAD" : "%d/%d", ammo, guns[gi].mag);
    uiText(W - 332.f, H - 62.f, s, 4.f, 0.95f, 0.97f, 1.f);
    if (reloadEnd > 0) {
        float t = std::clamp(1.f - float((reloadEnd - now) / guns[gi].reload), 0.f, 1.f);
        uiBox(W - 350.f, H - 28.f, 330.f * t, 4.f, 1.f, 0.65f, 0.15f, 1.f);
    } else if (guns[gi].cat == 4 && nextShot > now) {
        float cycle = 60.f / guns[gi].rpm;
        float t = std::clamp(1.f - float((nextShot - now) / cycle), 0.f, 1.f);
        uiBox(W - 350.f, H - 28.f, 330.f * t, 4.f, 0.f, 0.85f, 1.f, 0.95f);
    }

    std::snprintf(s, sizeof s, "ESC MENU  WHEEL GUN  R RELOAD  F INSPECT  RMB SCOPE  UP/DN SENS %.2f  G GUIDE", sens);
    uiText(16.f, H - 20.f, s, 1.5f, 0.58f, 0.66f, 0.75f);

    if (menuOpen) drawMenu();

    flushUI();
    SDL_GL_SwapWindow(win);
}

int main(int, char**) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

    SDL_AudioSpec spec = {SDL_AUDIO_F32, 1, 48000};
    snd = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (snd) SDL_ResumeAudioStreamDevice(snd);

    win = SDL_CreateWindow("aimtrainer", 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    if (!win) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 1;
    }
    glCtx = SDL_GL_CreateContext(win);
    if (!glCtx) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(0);
    SDL_SetWindowRelativeMouseMode(win, true);

    if (!loadGLProcs()) {
        std::fprintf(stderr, "Failed to load OpenGL 3.3 functions\n");
        return 1;
    }
    initShaders();

    std::ifstream in("config/settings.ini");
    std::string line;
    while (std::getline(in, line)) {
        std::sscanf(line.c_str(), "sensitivity=%f", &sens);
        std::sscanf(line.c_str(), "zoom_ratio=%f", &zoomRatio);
        int tmp = 0;
        if (std::sscanf(line.c_str(), "follow_recoil=%d", &tmp) == 1) followRecoil = tmp != 0;
        std::sscanf(line.c_str(), "ch_size=%f", &chSize);
        std::sscanf(line.c_str(), "ch_thick=%f", &chThick);
        std::sscanf(line.c_str(), "ch_gap=%f", &chGap);
        std::sscanf(line.c_str(), "ch_outline_thick=%f", &chOutlineThick);
        std::sscanf(line.c_str(), "ch_alpha=%f", &chAlpha);
        std::sscanf(line.c_str(), "ch_r=%d", &chR);
        std::sscanf(line.c_str(), "ch_g=%d", &chG);
        std::sscanf(line.c_str(), "ch_b=%d", &chB);
        if (std::sscanf(line.c_str(), "ch_dot=%d", &tmp) == 1) chDot = tmp != 0;
        if (std::sscanf(line.c_str(), "ch_outline=%d", &tmp) == 1) chOutline = tmp != 0;
        if (std::sscanf(line.c_str(), "ch_t=%d", &tmp) == 1) chTStyle = tmp != 0;
        if (std::sscanf(line.c_str(), "bg_style=%d", &tmp) == 1) bgStyle = std::clamp(tmp, 0, BG_COUNT - 1);
    }
    in.close();

    equip(gi);
    spawn();

    runApp = true;
    bool held = false;
    Uint64 last = SDL_GetTicksNS();
    while (runApp) {
        Uint64 t = SDL_GetTicksNS();
        float dt = (t - last) / 1e9f;
        last = t;
        now = t / 1e9;
        SDL_GetWindowSizeInPixels(win, &W, &H);

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) runApp = false;
            if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) {
                held = false;
                toggleMenu(!menuOpen);
                continue;
            }

            if (menuOpen) {
                if (e.type == SDL_EVENT_MOUSE_MOTION) {
                    toPixelXY(e.motion.x, e.motion.y, mouseX, mouseY);
                    if (dragSlider != 0) applySlider(buildMenuLayout(), mouseX);
                }
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                    float px = 0, py = 0;
                    toPixelXY(e.button.x, e.button.y, px, py);
                    mouseX = px; mouseY = py;
                    handleMenuClick(px, py);
                }
                if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) {
                    dragSlider = 0;
                }
                continue;
            }

            if (e.type == SDL_EVENT_MOUSE_MOTION) {
                float k = .022f * sens * (zoom ? (zoom == 1 ? 40 : 10) / 90.f * zoomRatio : 1);
                yaw += e.motion.xrel * k;
                pitch = std::clamp(pitch - e.motion.yrel * k, -89.f, 89.f);
                swayX = std::clamp(swayX - e.motion.xrel * 0.0005f, -0.04f, 0.04f);
                swayY = std::clamp(swayY + e.motion.yrel * 0.0005f, -0.04f, 0.04f);
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (e.button.button == SDL_BUTTON_LEFT) { held = true; fire(); }
                if (e.button.button == SDL_BUTTON_RIGHT && guns[gi].cat == 4 && reloadEnd == 0) {
                    rezoom = 0;
                    zoom = (zoom + 1) % 3;
                    zoomAt = now;
                }
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) held = false;
            if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.y != 0) equip(gi + (e.wheel.y > 0 ? -1 : 1));
            if (e.type == SDL_EVENT_KEY_DOWN) {
                SDL_Keycode k = e.key.key;
                if (k >= SDLK_F1 && k <= SDLK_F5) setMode(int(k - SDLK_F1));
                if (k >= SDLK_1 && k <= SDLK_5) {
                    int cat = int(k - SDLK_1) + 1;
                    for (int i = 1; i <= GUNS; i++)
                        if (guns[(gi + i) % GUNS].cat == cat) { equip(gi + i); break; }
                }
                if (k == SDLK_R) reload();
                if (k == SDLK_F && reloadEnd == 0) inspectAt = now;
                if (k == SDLK_G) guide = !guide;
                if (k == SDLK_UP) sens += .05f;
                if (k == SDLK_DOWN) sens = std::max(.05f, sens - .05f);
                if (mode == SPRAY && (k == SDLK_LEFTBRACKET || k == SDLK_RIGHTBRACKET)) {
                    sprayDist = std::clamp(sprayDist + (k == SDLK_LEFTBRACKET ? -100 : 100), 200.f, 1500.f);
                    holes.clear();
                    spawn();
                }
            }
        }

        if (!menuOpen) {
            if (reloadEnd > 0 && now >= reloadEnd) { ammo = guns[gi].mag; reloadEnd = 0; shot = 0; }
            if (rezoom && now >= nextShot) { zoom = rezoom; rezoom = 0; zoomAt = now; }
            if (held && guns[gi].autoFire) fire();
            if ((!held || !guns[gi].autoFire) && now - lastShot > std::max(.35, 90.0 / guns[gi].rpm)) shot = 0;

            SDL_FPoint p = shot ? recoil(shot - 1) : SDL_FPoint{0, 0};
            float blend = std::min(1.f, dt * 18);
            punchX += (p.x - punchX) * blend;
            punchY += (p.y - punchY) * blend;
            float swayDecay = std::min(1.f, dt * 10.f);
            swayX += (0.f - swayX) * swayDecay;
            swayY += (0.f - swayY) * swayDecay;

            if (now >= showAt) {
                ball.p.x += ball.vx * dt;
                ball.p.y += ball.vy * dt;
            }
            float a = atan2f(ball.p.x, ball.p.z) / RAD, el = atan2f(ball.p.y, ball.p.z) / RAD;
            if (mode == MOVING) {
                if (fabsf(a) > 32) ball.vx = a > 0 ? -fabsf(ball.vx) : fabsf(ball.vx);
                if (el > 14) ball.vy = -fabsf(ball.vy);
                if (el < -7) ball.vy = fabsf(ball.vy);
            }
            if ((mode == HOLD && now > showAt && fabsf(a) > 13) || (mode == FLICK && now - born > 1.2)) {
                missed++;
                spawn();
            }
        }
        draw();
        SDL_DelayNS(500000);
    }

    for (auto& m : weaponModels) m.destroy();
    std::ofstream("config/settings.ini")
        << "sensitivity=" << sens << "\n"
        << "zoom_ratio=" << zoomRatio << "\n"
        << "follow_recoil=" << (followRecoil ? 1 : 0) << "\n"
        << "ch_size=" << chSize << "\n"
        << "ch_thick=" << chThick << "\n"
        << "ch_gap=" << chGap << "\n"
        << "ch_outline_thick=" << chOutlineThick << "\n"
        << "ch_alpha=" << chAlpha << "\n"
        << "ch_r=" << chR << "\n"
        << "ch_g=" << chG << "\n"
        << "ch_b=" << chB << "\n"
        << "ch_dot=" << (chDot ? 1 : 0) << "\n"
        << "ch_outline=" << (chOutline ? 1 : 0) << "\n"
        << "ch_t=" << (chTStyle ? 1 : 0) << "\n"
        << "bg_style=" << bgStyle << "\n";
    SDL_GL_DestroyContext(glCtx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
