#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#include <cmath>
#include <cstdio>
#include <cstring>

struct GLProcs {
    PFNGLCREATESHADERPROC CreateShader;
    PFNGLSHADERSOURCEPROC ShaderSource;
    PFNGLCOMPILESHADERPROC CompileShader;
    PFNGLGETSHADERIVPROC GetShaderiv;
    PFNGLGETSHADERINFOLOGPROC GetShaderInfoLog;
    PFNGLDELETESHADERPROC DeleteShader;
    PFNGLCREATEPROGRAMPROC CreateProgram;
    PFNGLATTACHSHADERPROC AttachShader;
    PFNGLLINKPROGRAMPROC LinkProgram;
    PFNGLGETPROGRAMIVPROC GetProgramiv;
    PFNGLGETPROGRAMINFOLOGPROC GetProgramInfoLog;
    PFNGLUSEPROGRAMPROC UseProgram;
    PFNGLDELETEPROGRAMPROC DeleteProgram;
    PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation;
    PFNGLUNIFORM1IPROC Uniform1i;
    PFNGLUNIFORM1FPROC Uniform1f;
    PFNGLUNIFORM2FPROC Uniform2f;
    PFNGLUNIFORM3FPROC Uniform3f;
    PFNGLUNIFORM4FPROC Uniform4f;
    PFNGLUNIFORMMATRIX4FVPROC UniformMatrix4fv;
    PFNGLGENVERTEXARRAYSPROC GenVertexArrays;
    PFNGLBINDVERTEXARRAYPROC BindVertexArray;
    PFNGLDELETEVERTEXARRAYSPROC DeleteVertexArrays;
    PFNGLGENBUFFERSPROC GenBuffers;
    PFNGLBINDBUFFERPROC BindBuffer;
    PFNGLBUFFERDATAPROC BufferData;
    PFNGLBUFFERSUBDATAPROC BufferSubData;
    PFNGLDELETEBUFFERSPROC DeleteBuffers;
    PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray;
    PFNGLVERTEXATTRIBPOINTERPROC VertexAttribPointer;
    PFNGLGENERATEMIPMAPPROC GenerateMipmap;
    PFNGLACTIVETEXTUREPROC ActiveTexture;
};

inline GLProcs glp = {};

inline bool loadGLProcs() {
    bool ok = true;
    auto ld = [&](auto& fn, const char* name) {
        fn = reinterpret_cast<std::decay_t<decltype(fn)>>(SDL_GL_GetProcAddress(name));
        if (!fn) { std::fprintf(stderr, "Missing GL proc: %s\n", name); ok = false; }
    };
    ld(glp.CreateShader, "glCreateShader");
    ld(glp.ShaderSource, "glShaderSource");
    ld(glp.CompileShader, "glCompileShader");
    ld(glp.GetShaderiv, "glGetShaderiv");
    ld(glp.GetShaderInfoLog, "glGetShaderInfoLog");
    ld(glp.DeleteShader, "glDeleteShader");
    ld(glp.CreateProgram, "glCreateProgram");
    ld(glp.AttachShader, "glAttachShader");
    ld(glp.LinkProgram, "glLinkProgram");
    ld(glp.GetProgramiv, "glGetProgramiv");
    ld(glp.GetProgramInfoLog, "glGetProgramInfoLog");
    ld(glp.UseProgram, "glUseProgram");
    ld(glp.DeleteProgram, "glDeleteProgram");
    ld(glp.GetUniformLocation, "glGetUniformLocation");
    ld(glp.Uniform1i, "glUniform1i");
    ld(glp.Uniform1f, "glUniform1f");
    ld(glp.Uniform2f, "glUniform2f");
    ld(glp.Uniform3f, "glUniform3f");
    ld(glp.Uniform4f, "glUniform4f");
    ld(glp.UniformMatrix4fv, "glUniformMatrix4fv");
    ld(glp.GenVertexArrays, "glGenVertexArrays");
    ld(glp.BindVertexArray, "glBindVertexArray");
    ld(glp.DeleteVertexArrays, "glDeleteVertexArrays");
    ld(glp.GenBuffers, "glGenBuffers");
    ld(glp.BindBuffer, "glBindBuffer");
    ld(glp.BufferData, "glBufferData");
    ld(glp.BufferSubData, "glBufferSubData");
    ld(glp.DeleteBuffers, "glDeleteBuffers");
    ld(glp.EnableVertexAttribArray, "glEnableVertexAttribArray");
    ld(glp.VertexAttribPointer, "glVertexAttribPointer");
    ld(glp.GenerateMipmap, "glGenerateMipmap");
    ld(glp.ActiveTexture, "glActiveTexture");
    return ok;
}

inline GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glp.CreateShader(type);
    glp.ShaderSource(s, 1, &src, nullptr);
    glp.CompileShader(s);
    GLint ok = 0;
    glp.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glp.GetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader error:\n%s\n", log);
    }
    return s;
}

inline GLuint linkProgram(const char* vsSrc, const char* fsSrc) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSrc);
    GLuint p = glp.CreateProgram();
    glp.AttachShader(p, vs);
    glp.AttachShader(p, fs);
    glp.LinkProgram(p);
    GLint ok = 0;
    glp.GetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glp.GetProgramInfoLog(p, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Link error:\n%s\n", log);
    }
    glp.DeleteShader(vs);
    glp.DeleteShader(fs);
    return p;
}

struct Mat4 {
    float m[16] = {};
    static Mat4 identity() {
        Mat4 r; r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.f; return r;
    }
    static Mat4 mul(const Mat4& a, const Mat4& b) {
        Mat4 r;
        for (int c = 0; c < 4; c++)
            for (int row = 0; row < 4; row++)
                r.m[c*4 + row] = a.m[0*4 + row]*b.m[c*4 + 0]
                               + a.m[1*4 + row]*b.m[c*4 + 1]
                               + a.m[2*4 + row]*b.m[c*4 + 2]
                               + a.m[3*4 + row]*b.m[c*4 + 3];
        return r;
    }
    static Mat4 translate(float x, float y, float z) {
        Mat4 r = identity(); r.m[12] = x; r.m[13] = y; r.m[14] = z; return r;
    }
    static Mat4 scale(float x, float y, float z) {
        Mat4 r; r.m[0] = x; r.m[5] = y; r.m[10] = z; r.m[15] = 1.f; return r;
    }
    static Mat4 rotX(float rad) {
        Mat4 r = identity(); float c = cosf(rad), s = sinf(rad);
        r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r;
    }
    static Mat4 rotY(float rad) {
        Mat4 r = identity(); float c = cosf(rad), s = sinf(rad);
        r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r;
    }
    static Mat4 rotZ(float rad) {
        Mat4 r = identity(); float c = cosf(rad), s = sinf(rad);
        r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r;
    }
    static Mat4 perspective(float vfovRad, float aspect, float zn, float zf) {
        Mat4 r;
        float f = 1.f / tanf(vfovRad * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (zf + zn) / (zn - zf);
        r.m[11] = -1.f;
        r.m[14] = (2.f * zf * zn) / (zn - zf);
        return r;
    }
    static Mat4 ortho(float l, float r, float b, float t, float zn = -1.f, float zf = 1.f) {
        Mat4 res;
        res.m[0] = 2.f / (r - l);
        res.m[5] = 2.f / (t - b);
        res.m[10] = -2.f / (zf - zn);
        res.m[12] = -(r + l) / (r - l);
        res.m[13] = -(t + b) / (t - b);
        res.m[14] = -(zf + zn) / (zf - zn);
        res.m[15] = 1.f;
        return res;
    }
};
