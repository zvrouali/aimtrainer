#pragma once
#include "gl_util.h"
#include <zlib.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace glb_detail {

struct JsonVal {
    enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<JsonVal> a;
    std::map<std::string, JsonVal> o;

    const JsonVal& get(const char* k) const {
        static const JsonVal nil;
        if (type != Obj) return nil;
        auto it = o.find(k);
        return it == o.end() ? nil : it->second;
    }
    bool has(const char* k) const { return type == Obj && o.count(k) > 0; }
    int asInt(int def = -1) const { return type == Num ? int(n) : def; }
    float asFloat(float def = 0.f) const { return type == Num ? float(n) : def; }
    bool isNull() const { return type == Null; }
};

struct JsonParser {
    const char* p;
    const char* end;
    void ws() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++; }
    JsonVal parse() {
        ws();
        if (p >= end) return {};
        char c = *p;
        if (c == '{') return parseObj();
        if (c == '[') return parseArr();
        if (c == '"') { JsonVal v; v.type = JsonVal::Str; v.s = parseStr(); return v; }
        if (c == 't' && end - p >= 4 && std::memcmp(p, "true", 4) == 0) { p += 4; JsonVal v; v.type = JsonVal::Bool; v.b = true; return v; }
        if (c == 'f' && end - p >= 5 && std::memcmp(p, "false", 5) == 0) { p += 5; JsonVal v; v.type = JsonVal::Bool; v.b = false; return v; }
        if (c == 'n' && end - p >= 4 && std::memcmp(p, "null", 4) == 0) { p += 4; return {}; }
        char* np = nullptr;
        double num = std::strtod(p, &np);
        p = np;
        JsonVal v; v.type = JsonVal::Num; v.n = num; return v;
    }
    std::string parseStr() {
        p++;
        std::string r;
        while (p < end && *p != '"') {
            if (*p == '\\' && p + 1 < end) {
                p++;
                switch (*p) {
                    case '"': r.push_back('"'); break;
                    case '\\': r.push_back('\\'); break;
                    case '/': r.push_back('/'); break;
                    case 'b': r.push_back('\b'); break;
                    case 'f': r.push_back('\f'); break;
                    case 'n': r.push_back('\n'); break;
                    case 'r': r.push_back('\r'); break;
                    case 't': r.push_back('\t'); break;
                    case 'u': p += 4; r.push_back('?'); break;
                    default: r.push_back(*p); break;
                }
            } else {
                r.push_back(*p);
            }
            p++;
        }
        if (p < end) p++;
        return r;
    }
    JsonVal parseArr() {
        p++;
        JsonVal v; v.type = JsonVal::Arr;
        ws();
        if (p < end && *p == ']') { p++; return v; }
        while (p < end) {
            v.a.push_back(parse());
            ws();
            if (p < end && *p == ',') { p++; continue; }
            if (p < end && *p == ']') { p++; break; }
            break;
        }
        return v;
    }
    JsonVal parseObj() {
        p++;
        JsonVal v; v.type = JsonVal::Obj;
        ws();
        if (p < end && *p == '}') { p++; return v; }
        while (p < end) {
            ws();
            if (p >= end || *p != '"') break;
            std::string k = parseStr();
            ws();
            if (p < end && *p == ':') p++;
            v.o[std::move(k)] = parse();
            ws();
            if (p < end && *p == ',') { p++; continue; }
            if (p < end && *p == '}') { p++; break; }
            break;
        }
        return v;
    }
};

inline uint32_t readBE32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}
inline uint32_t readLE32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
inline int paeth(int a, int b, int c) {
    int p = a + b - c;
    int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

inline bool decodePNG(const uint8_t* data, size_t len, int& outW, int& outH, std::vector<uint8_t>& outRGBA) {
    static const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (len < 8 || std::memcmp(data, sig, 8) != 0) return false;
    size_t pos = 8;
    int w = 0, h = 0, bitDepth = 0, colorType = 0, interlace = 0;
    std::vector<uint8_t> idat;
    std::vector<uint8_t> plte;
    std::vector<uint8_t> trns;
    while (pos + 8 <= len) {
        uint32_t clen = readBE32(data + pos);
        const char* ctype = reinterpret_cast<const char*>(data + pos + 4);
        pos += 8;
        if (pos + clen + 4 > len) break;
        if (std::memcmp(ctype, "IHDR", 4) == 0 && clen >= 13) {
            w = int(readBE32(data + pos));
            h = int(readBE32(data + pos + 4));
            bitDepth = data[pos + 8];
            colorType = data[pos + 9];
            interlace = data[pos + 12];
        } else if (std::memcmp(ctype, "PLTE", 4) == 0) {
            plte.assign(data + pos, data + pos + clen);
        } else if (std::memcmp(ctype, "tRNS", 4) == 0) {
            trns.assign(data + pos, data + pos + clen);
        } else if (std::memcmp(ctype, "IDAT", 4) == 0) {
            idat.insert(idat.end(), data + pos, data + pos + clen);
        } else if (std::memcmp(ctype, "IEND", 4) == 0) {
            break;
        }
        pos += clen + 4;
    }
    if (w <= 0 || h <= 0 || interlace != 0 || (bitDepth != 8 && bitDepth != 16)) return false;
    int ch = 0;
    switch (colorType) {
        case 0: ch = 1; break;
        case 2: ch = 3; break;
        case 3: ch = 1; break;
        case 4: ch = 2; break;
        case 6: ch = 4; break;
        default: return false;
    }
    size_t bpp = size_t(ch) * (bitDepth / 8);
    size_t stride = size_t(w) * bpp;
    size_t rawSize = size_t(h) * (stride + 1);
    std::vector<uint8_t> raw(rawSize);
    uLongf destLen = uLongf(rawSize);
    if (uncompress(raw.data(), &destLen, idat.data(), uLong(idat.size())) != Z_OK) return false;

    std::vector<uint8_t> recon(size_t(h) * stride);
    for (int y = 0; y < h; y++) {
        uint8_t filter = raw[size_t(y) * (stride + 1)];
        const uint8_t* src = raw.data() + size_t(y) * (stride + 1) + 1;
        uint8_t* dst = recon.data() + size_t(y) * stride;
        const uint8_t* prev = y > 0 ? recon.data() + size_t(y - 1) * stride : nullptr;
        for (size_t x = 0; x < stride; x++) {
            uint8_t a = x >= bpp ? dst[x - bpp] : 0;
            uint8_t b = prev ? prev[x] : 0;
            uint8_t c = (prev && x >= bpp) ? prev[x - bpp] : 0;
            uint8_t v = src[x];
            switch (filter) {
                case 0: dst[x] = v; break;
                case 1: dst[x] = uint8_t(v + a); break;
                case 2: dst[x] = uint8_t(v + b); break;
                case 3: dst[x] = uint8_t(v + ((int(a) + int(b)) >> 1)); break;
                case 4: dst[x] = uint8_t(v + paeth(a, b, c)); break;
                default: return false;
            }
        }
    }
    outW = w; outH = h;
    outRGBA.resize(size_t(w) * size_t(h) * 4);
    size_t step = bitDepth / 8;
    for (int y = 0; y < h; y++) {
        const uint8_t* row = recon.data() + size_t(y) * stride;
        uint8_t* dst = outRGBA.data() + size_t(y) * size_t(w) * 4;
        for (int x = 0; x < w; x++) {
            const uint8_t* p = row + size_t(x) * bpp;
            if (colorType == 0) {
                dst[x*4+0] = dst[x*4+1] = dst[x*4+2] = p[0]; dst[x*4+3] = 255;
            } else if (colorType == 2) {
                dst[x*4+0] = p[0]; dst[x*4+1] = p[step]; dst[x*4+2] = p[step*2]; dst[x*4+3] = 255;
            } else if (colorType == 3) {
                size_t idx = size_t(p[0]) * 3;
                if (idx + 2 < plte.size()) {
                    dst[x*4+0] = plte[idx+0]; dst[x*4+1] = plte[idx+1]; dst[x*4+2] = plte[idx+2];
                    dst[x*4+3] = p[0] < trns.size() ? trns[p[0]] : 255;
                } else {
                    dst[x*4+0] = dst[x*4+1] = dst[x*4+2] = 128; dst[x*4+3] = 255;
                }
            } else if (colorType == 4) {
                dst[x*4+0] = dst[x*4+1] = dst[x*4+2] = p[0]; dst[x*4+3] = p[step];
            } else {
                dst[x*4+0] = p[0]; dst[x*4+1] = p[step]; dst[x*4+2] = p[step*2]; dst[x*4+3] = p[step*3];
            }
        }
    }
    return true;
}

inline GLuint uploadTexture(const uint8_t* rgba, int w, int h, bool srgb) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glp.GenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return tex;
}

}

struct GLBVertex {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
    float tx, ty, tz, tw;
};

struct GLBSubMesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei indexCount = 0;
    GLuint baseColorTex = 0;
    GLuint normalTex = 0;
    GLuint mrTex = 0;
    float baseColor[4] = {0.8f, 0.8f, 0.8f, 1.f};
    float metallic = 0.0f;
    float roughness = 0.7f;
};

struct GLBModel {
    std::vector<GLBSubMesh> meshes;
    float minB[3] = {1e9f, 1e9f, 1e9f};
    float maxB[3] = {-1e9f, -1e9f, -1e9f};
    bool loaded = false;

    void destroy() {
        for (auto& m : meshes) {
            if (m.vao) glp.DeleteVertexArrays(1, &m.vao);
            if (m.vbo) glp.DeleteBuffers(1, &m.vbo);
            if (m.ebo) glp.DeleteBuffers(1, &m.ebo);
            if (m.baseColorTex) glDeleteTextures(1, &m.baseColorTex);
            if (m.normalTex) glDeleteTextures(1, &m.normalTex);
            if (m.mrTex) glDeleteTextures(1, &m.mrTex);
        }
        meshes.clear();
        loaded = false;
    }

    bool load(const std::string& path) {
        using namespace glb_detail;
        destroy();
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f) { std::fprintf(stderr, "Cannot open GLB: %s\n", path.c_str()); return false; }
        std::streamsize fsize = f.tellg();
        if (fsize < 20) return false;
        f.seekg(0);
        std::vector<uint8_t> buf(static_cast<size_t>(fsize));
        f.read(reinterpret_cast<char*>(buf.data()), fsize);

        if (readLE32(buf.data()) != 0x46546C67u) return false; // "glTF"
        uint32_t jsonLen = readLE32(buf.data() + 12);
        uint32_t jsonType = readLE32(buf.data() + 16);
        if (jsonType != 0x4E4F534Au || 20 + jsonLen > buf.size()) return false; // "JSON"

        const char* jsonPtr = reinterpret_cast<const char*>(buf.data() + 20);
        JsonParser jp{jsonPtr, jsonPtr + jsonLen};
        JsonVal root = jp.parse();

        size_t binOff = 20 + jsonLen;
        if (binOff + 8 > buf.size()) return false;
        uint32_t binLen = readLE32(buf.data() + binOff);
        uint32_t binType = readLE32(buf.data() + binOff + 4);
        if (binType != 0x004E4942u) return false; // "BIN\0"
        const uint8_t* bin = buf.data() + binOff + 8;

        const auto& bvs = root.get("bufferViews").a;
        const auto& accs = root.get("accessors").a;
        const auto& imgs = root.get("images").a;
        const auto& texs = root.get("textures").a;
        const auto& mats = root.get("materials").a;
        const auto& meshesJ = root.get("meshes").a;

        auto decodeTex = [&](int texIdx, bool srgb) -> GLuint {
            if (texIdx < 0 || texIdx >= int(texs.size())) return 0;
            int srcIdx = texs[texIdx].get("source").asInt(-1);
            if (srcIdx < 0 || srcIdx >= int(imgs.size())) return 0;
            int bvIdx = imgs[srcIdx].get("bufferView").asInt(-1);
            if (bvIdx < 0 || bvIdx >= int(bvs.size())) return 0;
            size_t off = size_t(bvs[bvIdx].get("byteOffset").asInt(0));
            size_t len = size_t(bvs[bvIdx].get("byteLength").asInt(0));
            if (off + len > binLen) return 0;
            int w = 0, h = 0;
            std::vector<uint8_t> rgba;
            if (!decodePNG(bin + off, len, w, h, rgba)) return 0;
            return uploadTexture(rgba.data(), w, h, srgb);
        };

        auto accPtr = [&](int accIdx, int& count, int& compType, size_t& stride) -> const uint8_t* {
            if (accIdx < 0 || accIdx >= int(accs.size())) return nullptr;
            const auto& acc = accs[accIdx];
            int bvIdx = acc.get("bufferView").asInt(-1);
            if (bvIdx < 0 || bvIdx >= int(bvs.size())) return nullptr;
            const auto& bv = bvs[bvIdx];
            count = acc.get("count").asInt(0);
            compType = acc.get("componentType").asInt(0);
            size_t off = size_t(bv.get("byteOffset").asInt(0)) + size_t(acc.get("byteOffset").asInt(0));
            stride = size_t(bv.get("byteStride").asInt(0));
            return bin + off;
        };

        minB[0] = minB[1] = minB[2] = 1e9f;
        maxB[0] = maxB[1] = maxB[2] = -1e9f;

        std::map<std::pair<int, bool>, GLuint> texCache;
        auto getTex = [&](int texIdx, bool srgb) -> GLuint {
            if (texIdx < 0) return 0;
            auto key = std::make_pair(texIdx, srgb);
            auto it = texCache.find(key);
            if (it != texCache.end()) return it->second;
            GLuint t = decodeTex(texIdx, srgb);
            texCache[key] = t;
            return t;
        };

        for (const auto& mj : meshesJ) {
            for (const auto& prim : mj.get("primitives").a) {
                const auto& attrs = prim.get("attributes");
                int posAcc = attrs.get("POSITION").asInt(-1);
                int normAcc = attrs.get("NORMAL").asInt(-1);
                int uvAcc = attrs.get("TEXCOORD_0").asInt(-1);
                int tanAcc = attrs.get("TANGENT").asInt(-1);
                int idxAcc = prim.get("indices").asInt(-1);
                if (posAcc < 0 || idxAcc < 0) continue;

                int vc = 0, ct = 0; size_t pStride = 0, nStride = 0, uStride = 0, tStride = 0;
                const uint8_t* pPtr = accPtr(posAcc, vc, ct, pStride);
                if (!pPtr || vc <= 0) continue;
                if (pStride == 0) pStride = 12;

                int nc = 0, nct = 0;
                const uint8_t* nPtr = accPtr(normAcc, nc, nct, nStride);
                if (nStride == 0) nStride = 12;

                int uc = 0, uct = 0;
                const uint8_t* uPtr = accPtr(uvAcc, uc, uct, uStride);
                if (uStride == 0) uStride = 8;

                int tc = 0, tct = 0;
                const uint8_t* tPtr = accPtr(tanAcc, tc, tct, tStride);
                if (tStride == 0) tStride = 16;

                std::vector<GLBVertex> verts(vc);
                for (int i = 0; i < vc; i++) {
                    GLBVertex& v = verts[i];
                    const float* p = reinterpret_cast<const float*>(pPtr + i * pStride);
                    v.px = p[0]; v.py = p[1]; v.pz = p[2];
                    for (int k = 0; k < 3; k++) {
                        minB[k] = std::min(minB[k], p[k]);
                        maxB[k] = std::max(maxB[k], p[k]);
                    }
                    if (nPtr && i < nc) {
                        const float* n = reinterpret_cast<const float*>(nPtr + i * nStride);
                        v.nx = n[0]; v.ny = n[1]; v.nz = n[2];
                    } else { v.nx = 0; v.ny = 1; v.nz = 0; }
                    if (uPtr && i < uc) {
                        const float* uv = reinterpret_cast<const float*>(uPtr + i * uStride);
                        v.u = uv[0]; v.v = uv[1];
                    } else { v.u = 0; v.v = 0; }
                    if (tPtr && i < tc) {
                        const float* t = reinterpret_cast<const float*>(tPtr + i * tStride);
                        v.tx = t[0]; v.ty = t[1]; v.tz = t[2]; v.tw = t[3];
                    } else { v.tx = 1; v.ty = 0; v.tz = 0; v.tw = 1; }
                }

                int ic = 0, ict = 0; size_t iStride = 0;
                const uint8_t* iPtr = accPtr(idxAcc, ic, ict, iStride);
                if (!iPtr || ic <= 0) continue;
                std::vector<uint32_t> indices(ic);
                if (ict == 5125) {
                    for (int i = 0; i < ic; i++) indices[i] = reinterpret_cast<const uint32_t*>(iPtr)[i];
                } else if (ict == 5123) {
                    for (int i = 0; i < ic; i++) indices[i] = reinterpret_cast<const uint16_t*>(iPtr)[i];
                } else if (ict == 5121) {
                    for (int i = 0; i < ic; i++) indices[i] = iPtr[i];
                }

                GLBSubMesh sm;
                sm.indexCount = GLsizei(ic);
                int matIdx = prim.get("material").asInt(-1);
                if (matIdx >= 0 && matIdx < int(mats.size())) {
                    const auto& mat = mats[matIdx];
                    const auto& pbr = mat.get("pbrMetallicRoughness");
                    if (pbr.has("baseColorFactor")) {
                        const auto& bc = pbr.get("baseColorFactor").a;
                        for (int k = 0; k < 4 && k < int(bc.size()); k++) sm.baseColor[k] = bc[k].asFloat(1.f);
                    }
                    if (pbr.has("metallicFactor")) sm.metallic = pbr.get("metallicFactor").asFloat(0.f);
                    if (pbr.has("roughnessFactor")) sm.roughness = pbr.get("roughnessFactor").asFloat(0.7f);
                    if (pbr.has("baseColorTexture"))
                        sm.baseColorTex = getTex(pbr.get("baseColorTexture").get("index").asInt(-1), true);
                    if (pbr.has("metallicRoughnessTexture"))
                        sm.mrTex = getTex(pbr.get("metallicRoughnessTexture").get("index").asInt(-1), false);
                    if (mat.has("normalTexture"))
                        sm.normalTex = getTex(mat.get("normalTexture").get("index").asInt(-1), false);
                }

                glp.GenVertexArrays(1, &sm.vao);
                glp.GenBuffers(1, &sm.vbo);
                glp.GenBuffers(1, &sm.ebo);
                glp.BindVertexArray(sm.vao);

                glp.BindBuffer(GL_ARRAY_BUFFER, sm.vbo);
                glp.BufferData(GL_ARRAY_BUFFER, GLsizeiptr(verts.size() * sizeof(GLBVertex)), verts.data(), GL_STATIC_DRAW);

                glp.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, sm.ebo);
                glp.BufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(indices.size() * sizeof(uint32_t)), indices.data(), GL_STATIC_DRAW);

                glp.EnableVertexAttribArray(0);
                glp.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GLBVertex), reinterpret_cast<void*>(offsetof(GLBVertex, px)));
                glp.EnableVertexAttribArray(1);
                glp.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GLBVertex), reinterpret_cast<void*>(offsetof(GLBVertex, nx)));
                glp.EnableVertexAttribArray(2);
                glp.VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GLBVertex), reinterpret_cast<void*>(offsetof(GLBVertex, u)));
                glp.EnableVertexAttribArray(3);
                glp.VertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(GLBVertex), reinterpret_cast<void*>(offsetof(GLBVertex, tx)));

                glp.BindVertexArray(0);
                meshes.push_back(sm);
            }
        }
        loaded = !meshes.empty();
        return loaded;
    }
};
