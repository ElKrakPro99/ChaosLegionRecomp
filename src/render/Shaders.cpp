// src/render/Shaders.cpp
#include "render/Shaders.h"
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>

static std::string ReadFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return {};
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

ShaderManager::ShaderManager() {}
ShaderManager::~ShaderManager() { Shutdown(); }

bool ShaderManager::Init(const std::string& glslDir) {
    glslDir_ = glslDir;
    programs_.clear();
    uniformCache_.clear();

    const ShaderID ids[] = {
        VS_M4X4_FOG_COLOR_UV0,       // vs_00.vert + ps_basic.frag
        VS_M4X4_FOG_VCOLOR_UV0,      // vs_01.vert + ps_basic.frag
        VS_M4X4_ENV_OBJ,             // vs_06.vert + ps_06.frag   ← NUEVO (chrome)
    };

    bool ok = true;
    for (ShaderID id : ids) {
        if (!LoadOne(id)) ok = false;
    }
    std::cout << "[Shaders] Cargados " << programs_.size() << " shaders\n";
    return ok;
}

void ShaderManager::Shutdown() {
    for (auto& kv : programs_) {
        if (kv.second) glDeleteProgram(kv.second);
    }
    programs_.clear();
    uniformCache_.clear();
}

const char* ShaderManager::VertPath(ShaderID id) {
    switch (id) {
        case VS_M4X4_FOG_COLOR_UV0:      return "vs_00.vert";
        case VS_M4X4_FOG_COLOR_UV0_SKIN: return "vs_00_skinned.vert";
        case VS_M4X4_FOG_VCOLOR_UV0:     return "vs_01.vert";
        case VS_M4X4_ENV_OBJ:            return "vs_06.vert";   // ← AGREGAR ESTA LÍNEA
        default: return nullptr;
    }
}

const char* ShaderManager::FragPath(ShaderID id) {
    switch (id) {
        case PS_CHROME_X16:    return "ps_00.frag";
        case PS_CHROME_SIMPLE: return "ps_02.frag";
        case VS_M4X4_ENV_OBJ:  return "ps_06_env.frag";   // ← CAMBIA de ps_06.frag
        default:               return "ps_basic.frag";
    }
}

GLuint ShaderManager::CompileShader(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
        std::cerr << "[Shaders] Compile error:\n" << log << "\n";
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

GLuint ShaderManager::LinkProgram(GLuint vs, GLuint fs) {
    GLuint p = glCreateProgram();
    if (vs) glAttachShader(p, vs);
    if (fs) glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        std::cerr << "[Shaders] Link error:\n" << log << "\n";
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

bool ShaderManager::LoadOne(ShaderID id) {
    const char* vp = VertPath(id);
    const char* fp = FragPath(id);

    GLuint vs = 0, fs = 0;
    if (vp) {
        std::string src = ReadFile(glslDir_ + "/" + vp);
        if (src.empty()) {
            std::cerr << "[Shaders] No se pudo leer " << vp << "\n";
            return false;
        }
        vs = CompileShader(GL_VERTEX_SHADER, src.c_str());
        if (!vs) return false;
    }
    if (fp) {
        std::string src = ReadFile(glslDir_ + "/" + fp);
        if (src.empty()) {
            std::cerr << "[Shaders] No se pudo leer " << fp << "\n";
            return false;
        }
        fs = CompileShader(GL_FRAGMENT_SHADER, src.c_str());
        if (!fs) return false;
    }
    if (!vs && !fs) return false;

    GLuint p = LinkProgram(vs, fs);
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    if (!p) return false;

    programs_[id] = p;
    return true;
}

void ShaderManager::Use(ShaderID id) {
    auto it = programs_.find(id);
    if (it != programs_.end()) {
        glUseProgram(it->second);
        current_ = id;
    }
}

GLuint ShaderManager::Program(ShaderID id) const {
    auto it = programs_.find(id);
    return (it != programs_.end()) ? it->second : 0;
}

GLint ShaderManager::GetUniformLocation(ShaderID id, const char* name) {
    auto& cache = uniformCache_[id];
    auto it = cache.find(name);
    if (it != cache.end()) return it->second;
    GLuint p = Program(id);
    if (!p) return -1;
    GLint loc = glGetUniformLocation(p, name);
    cache[name] = loc;
    return loc;
}

void ShaderManager::SetUniform(const char* name, int v) {
    GLint loc = GetUniformLocation(current_, name);
    if (loc >= 0) glUniform1i(loc, v);
}
void ShaderManager::SetUniform(const char* name, float v) {
    GLint loc = GetUniformLocation(current_, name);
    if (loc >= 0) glUniform1f(loc, v);
}
void ShaderManager::SetUniform(const char* name, const glm::vec3& v) {
    GLint loc = GetUniformLocation(current_, name);
    if (loc >= 0) glUniform3fv(loc, 1, glm::value_ptr(v));
}
void ShaderManager::SetUniform(const char* name, const glm::vec4& v) {
    GLint loc = GetUniformLocation(current_, name);
    if (loc >= 0) glUniform4fv(loc, 1, glm::value_ptr(v));
}
void ShaderManager::SetUniform(const char* name, const glm::mat4& m) {
    GLint loc = GetUniformLocation(current_, name);
    if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(m));
}
void ShaderManager::SetUniformSampler(const char* name, int unit) {
    GLint loc = GetUniformLocation(current_, name);
    if (loc >= 0) glUniform1i(loc, unit);
}