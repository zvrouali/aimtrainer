#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

static constexpr float CS2_VIEW_RECOIL_TRACKING = 0.45f;

struct RecoilPt { float x, y; };

// AK-47 (30 bullets, ~11.4 x 7.2 deg)
inline const std::vector<RecoilPt>& getAK47Pattern() {
    static const std::vector<RecoilPt> p = []() {
        static const int dx[30] = {
              0,  -4,   4,  -3,  -1,  13,   8,  13, -17, -42,
            -21,  12, -15, -26,  -3,  40,  19,  14,  27,  33,
            -21,   7,  -7,  -8,  19,   5, -20, -33, -45, -14
        };
        static const int dy[30] = {
              0,   7,  19,  29,  31,  31,  28,  21,  12,  -3,
              2,  11,   7,  -8,   4,   1,   7,  10,   0, -10,
             -2,   3,   9,   4,  -3,   6,  -1,  -4, -21,   1
        };
        std::vector<RecoilPt> v(30);
        int cx = 0, cy = 0;
        const float k = 0.0537f;
        for (int i = 0; i < 30; i++) {
            cx += dx[i];
            cy += dy[i];
            v[i] = { -cx * k, cy * k };
        }
        return v;
    }();
    return p;
}

// M4A4 (30 bullets)
inline const std::vector<RecoilPt>& getM4A4Pattern() {
    static const std::vector<RecoilPt> p = {
        { 0.00f, 0.00f}, { 0.05f, 0.45f}, {-0.05f, 1.15f}, { 0.12f, 2.15f}, { 0.18f, 3.25f},
        { 0.10f, 4.45f}, {-0.12f, 5.60f}, {-0.38f, 6.60f}, {-0.62f, 7.45f}, {-0.45f, 8.10f},
        { 0.35f, 8.55f}, { 1.35f, 8.80f}, { 2.30f, 8.90f}, { 3.00f, 8.75f}, { 3.20f, 8.85f},
        { 2.55f, 9.05f}, { 1.40f, 9.15f}, { 0.10f, 9.10f}, {-1.15f, 9.00f}, {-2.25f, 8.80f},
        {-2.85f, 8.65f}, {-3.05f, 8.75f}, {-2.60f, 8.90f}, {-1.70f, 9.00f}, {-0.55f, 9.10f},
        { 0.55f, 9.20f}, { 1.35f, 9.28f}, { 1.95f, 9.15f}, { 2.15f, 9.00f}, { 1.85f, 9.05f}
    };
    return p;
}

// M4A1-S (20 bullets)
inline const std::vector<RecoilPt>& getM4A1SPattern() {
    static const std::vector<RecoilPt> p = {
        { 0.00f, 0.00f}, { 0.02f, 0.38f}, { 0.08f, 0.95f}, { 0.05f, 1.72f}, {-0.08f, 2.58f},
        {-0.22f, 3.45f}, {-0.35f, 4.25f}, {-0.28f, 4.95f}, { 0.05f, 5.45f}, { 0.65f, 5.75f},
        { 1.35f, 5.90f}, { 2.05f, 5.92f}, { 2.40f, 5.80f}, { 1.90f, 5.70f}, { 0.95f, 5.78f},
        {-0.25f, 5.88f}, {-1.35f, 5.98f}, {-2.10f, 6.08f}, {-2.25f, 6.02f}, {-1.70f, 5.95f}
    };
    return p;
}

// Galil AR (35 bullets)
inline const std::vector<RecoilPt>& getGalilPattern() {
    static const std::vector<RecoilPt> p = {
        { 0.00f, 0.00f}, { 0.12f, 0.42f}, { 0.28f, 1.02f}, { 0.35f, 1.78f}, { 0.22f, 2.65f},
        {-0.05f, 3.52f}, {-0.30f, 4.38f}, {-0.45f, 5.15f}, {-0.20f, 5.82f}, { 0.55f, 6.32f},
        { 1.45f, 6.65f}, { 2.40f, 6.82f}, { 3.15f, 6.85f}, { 3.55f, 6.72f}, { 3.05f, 6.80f},
        { 2.05f, 6.95f}, { 0.85f, 7.10f}, {-0.45f, 7.22f}, {-1.65f, 7.28f}, {-2.65f, 7.20f},
        {-3.35f, 7.10f}, {-3.55f, 7.18f}, {-3.05f, 7.30f}, {-2.10f, 7.42f}, {-0.95f, 7.48f},
        { 0.30f, 7.42f}, { 1.45f, 7.32f}, { 2.35f, 7.25f}, { 2.85f, 7.32f}, { 2.60f, 7.42f},
        { 1.85f, 7.48f}, { 0.75f, 7.45f}, {-0.40f, 7.38f}, {-1.35f, 7.30f}, {-1.95f, 7.35f}
    };
    return p;
}

// AUG (30 bullets)
inline const std::vector<RecoilPt>& getAUGPattern() {
    static const std::vector<RecoilPt> p = {
        { 0.00f, 0.00f}, { 0.05f, 0.36f}, { 0.14f, 0.90f}, { 0.10f, 1.58f}, {-0.08f, 2.38f},
        {-0.35f, 3.25f}, {-0.62f, 4.15f}, {-0.88f, 5.02f}, {-1.15f, 5.82f}, {-1.35f, 6.48f},
        {-1.10f, 6.95f}, {-0.45f, 7.22f}, { 0.50f, 7.35f}, { 1.50f, 7.38f}, { 2.35f, 7.32f},
        { 2.95f, 7.38f}, { 3.10f, 7.50f}, { 2.65f, 7.62f}, { 1.85f, 7.72f}, { 0.85f, 7.78f},
        {-0.25f, 7.82f}, {-1.25f, 7.76f}, {-2.05f, 7.68f}, {-2.45f, 7.60f}, {-2.35f, 7.65f},
        {-1.80f, 7.72f}, {-0.95f, 7.78f}, { 0.05f, 7.84f}, { 0.95f, 7.80f}, { 1.65f, 7.75f}
    };
    return p;
}

// MP9 (30 bullets)
inline const std::vector<RecoilPt>& getMP9Pattern() {
    static const std::vector<RecoilPt> p = {
        { 0.00f, 0.00f}, {-0.08f, 0.55f}, { 0.05f, 1.30f}, { 0.25f, 2.25f}, { 0.55f, 3.30f},
        { 0.72f, 4.45f}, { 0.55f, 5.55f}, { 0.10f, 6.52f}, {-0.65f, 7.35f}, {-1.55f, 7.95f},
        {-2.45f, 8.38f}, {-3.15f, 8.62f}, {-3.45f, 8.70f}, {-2.95f, 8.62f}, {-1.95f, 8.55f},
        {-0.70f, 8.65f}, { 0.70f, 8.78f}, { 2.00f, 8.90f}, { 3.05f, 8.98f}, { 3.65f, 8.92f},
        { 3.55f, 8.85f}, { 2.85f, 8.95f}, { 1.75f, 9.05f}, { 0.45f, 9.13f}, {-0.85f, 9.05f},
        {-1.95f, 8.95f}, {-2.75f, 8.85f}, {-3.05f, 8.92f}, {-2.55f, 9.00f}, {-1.65f, 9.05f}
    };
    return p;
}

// MP7 (30 bullets)
inline const std::vector<RecoilPt>& getMP7Pattern() {
    static const std::vector<RecoilPt> p = {
        { 0.00f, 0.00f}, { 0.04f, 0.35f}, {-0.02f, 0.85f}, {-0.12f, 1.48f}, {-0.22f, 2.20f},
        {-0.18f, 2.95f}, { 0.02f, 3.70f}, { 0.28f, 4.38f}, { 0.52f, 4.95f}, { 0.65f, 5.42f},
        { 0.42f, 5.75f}, {-0.10f, 5.95f}, {-0.75f, 6.08f}, {-1.32f, 6.12f}, {-1.65f, 6.05f},
        {-1.45f, 5.98f}, {-0.85f, 6.05f}, {-0.10f, 6.12f}, { 0.65f, 6.18f}, { 1.30f, 6.22f},
        { 1.68f, 6.27f}, { 1.55f, 6.18f}, { 1.05f, 6.10f}, { 0.35f, 6.05f}, {-0.40f, 6.08f},
        {-1.05f, 6.15f}, {-1.45f, 6.22f}, {-1.35f, 6.20f}, {-0.85f, 6.15f}, {-0.20f, 6.10f}
    };
    return p;
}

// PP-Bizon (64 bullets)
inline const std::vector<RecoilPt>& getBizonPattern() {
    static const std::vector<RecoilPt> p = []() {
        std::vector<RecoilPt> v(64);
        v[0] = {0.f, 0.f};
        for (int i = 1; i < 64; i++) {
            if (i <= 10) {
                float t = float(i) / 10.f;
                v[i] = {sinf(t * 2.2f) * 0.45f, t * 6.1f};
            } else {
                float s = float(i - 10);
                v[i] = {sinf(s * 0.38f) * 2.4f, 6.1f + sinf(s * 0.19f) * 0.55f};
            }
        }
        return v;
    }();
    return p;
}

// Negev (150 bullets)
inline const std::vector<RecoilPt>& getNegevPattern() {
    static const std::vector<RecoilPt> p = []() {
        std::vector<RecoilPt> v(150);
        const RecoilPt ramp[15] = {
            {0.00f,0.00f}, {0.15f,0.85f}, {0.40f,1.95f}, {0.72f,3.25f}, {0.95f,4.60f},
            {0.80f,5.90f}, {0.35f,7.05f}, {-0.30f,7.95f}, {-0.95f,8.45f}, {-1.25f,8.30f},
            {-0.95f,7.60f}, {-0.55f,6.95f}, {-0.25f,6.50f}, {-0.08f,6.28f}, {0.00f,6.20f}
        };
        for (int i = 0; i < 15; i++) v[i] = ramp[i];
        for (int i = 15; i < 150; i++) {
            float s = float(i - 15);
            v[i] = {sinf(s * 0.7f) * 0.22f, 6.20f + cosf(s * 0.5f) * 0.15f};
        }
        return v;
    }();
    return p;
}

// CZ75-Auto (12 bullets)
inline const std::vector<RecoilPt>& getCZ75Pattern() {
    static const std::vector<RecoilPt> p = {
        {0.00f,0.00f}, {0.08f,0.85f}, {-0.10f,1.95f}, {0.20f,3.15f}, {0.55f,4.30f},
        {0.35f,5.25f}, {-0.25f,5.95f}, {-0.85f,6.40f}, {-1.10f,6.65f}, {-0.75f,6.75f},
        {-0.15f,6.80f}, {0.45f,6.78f}
    };
    return p;
}

inline const std::vector<RecoilPt>& getDeaglePattern() {
    static const std::vector<RecoilPt> p = {
        {0.00f,0.00f}, {0.05f,1.85f}, {-0.18f,3.45f}, {0.22f,4.70f}, {-0.30f,5.55f},
        {0.35f,6.10f}, {-0.20f,6.45f}
    };
    return p;
}

inline const std::vector<RecoilPt>& getDualsPattern() {
    static const std::vector<RecoilPt> p = []() {
        std::vector<RecoilPt> v(30);
        v[0] = {0.f, 0.f};
        for (int i = 1; i < 30; i++) {
            float y = std::min(4.2f, 0.65f * i);
            float x = (i % 2 == 0 ? 1.f : -1.f) * std::min(0.6f, 0.08f * i);
            v[i] = {x, y};
        }
        return v;
    }();
    return p;
}

inline const std::vector<RecoilPt>& getZeroPattern() {
    static const std::vector<RecoilPt> p = {{0.f, 0.f}};
    return p;
}

inline const std::vector<RecoilPt>& getWeaponRecoilTable(const char* name) {
    if (std::strcmp(name, "AK-47") == 0)         return getAK47Pattern();
    if (std::strcmp(name, "M4A4") == 0)          return getM4A4Pattern();
    if (std::strcmp(name, "M4A1-S") == 0)        return getM4A1SPattern();
    if (std::strcmp(name, "Galil AR") == 0)      return getGalilPattern();
    if (std::strcmp(name, "AUG") == 0)           return getAUGPattern();
    if (std::strcmp(name, "MP9") == 0)           return getMP9Pattern();
    if (std::strcmp(name, "MP7") == 0)           return getMP7Pattern();
    if (std::strcmp(name, "PP-Bizon") == 0)      return getBizonPattern();
    if (std::strcmp(name, "Negev") == 0)         return getNegevPattern();
    if (std::strcmp(name, "CZ75-Auto") == 0)     return getCZ75Pattern();
    if (std::strcmp(name, "Desert Eagle") == 0)  return getDeaglePattern();
    if (std::strcmp(name, "Dual Berettas") == 0) return getDualsPattern();
    return getZeroPattern();
}
