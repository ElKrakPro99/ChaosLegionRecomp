// include/render/Shaders.h
#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

// ─── IDs de los shaders (46 en total, mapeo 1:1 con los .asm) ───
enum ShaderID : int {
    // ─── Vertex shaders (base, vs.1.0) ───
    VS_M4X4_FOG_COLOR_UV0 = 0,   // vs_00
    VS_M4X4_FOG_VCOLOR_UV0,      // vs_01
    VS_M4X4_FOG_EXP,             // vs_02
    VS_M4X4_LIGHTMAP,            // vs_03
    VS_M4X4_SPECULAR,            // vs_04
    VS_M4X4_3LIGHTS,             // vs_05
    VS_M4X4_ENV_OBJ,             // vs_06
    VS_M4X4_SPECULAR2,           // vs_07
    VS_M4X4_3LIGHTS_OBJ,         // vs_08
    VS_M4X4_3LIGHTS_TS,          // vs_09
    VS_M4X4_FOG_PROJ,            // vs_10
    VS_M4X4_FOG_LIGHTMAP,        // vs_11
    VS_M4X4_DEPTH_ONLY,          // vs_12
    VS_M4X4_PROJ_UV,             // vs_13
    VS_M4X4_FOG_NORMAL,          // vs_14

    // ─── Vertex shaders (skinned, vs.1.1) ───
    VS_M4X4_FOG_COLOR_UV0_SKIN = 32,
    VS_M4X4_FOG_EXP_SKIN,
    VS_M4X4_LIGHTMAP_SKIN,
    VS_M4X4_3LIGHTS_SKIN,
    VS_M4X4_ENV_OBJ_SKIN,
    VS_M4X4_3LIGHTS_OBJ_SKIN,
    VS_M4X4_FOG_PROJ_SKIN,
    VS_M4X4_FOG_LIGHTMAP_SKIN,
    VS_M4X4_DEPTH_ONLY_SKIN,
    VS_M4X4_PROJ_UV_SKIN,
    VS_M4X4_FOG_NORMAL_SKIN,
    VS_SHADOW_VOLUME,
    VS_LIT_3LIGHTS,              // vs_15_alt
    VS_LIT_3LIGHTS_NO_SPEC,      // vs_16_alt

    // ─── Pixel shaders ───
    PS_CHROME_X16 = 100,         // ps_00
    PS_CHROME_X16_T2,            // ps_01
    PS_CHROME_SIMPLE,            // ps_02
    PS_CHROME_SIMPLE_T2,         // ps_03
    PS_3LIGHTS,                  // ps_05
    PS_CUBEMAP,                  // ps_06
    PS_1_4_BLUR,                 // ps_07
    PS_1_4_COPY,                 // ps_08
};

class ShaderManager {
public:
    ShaderManager();
    ~ShaderManager();

    bool Init(const std::string& glslDir = "glsl");
    void Shutdown();

    // Programa activo
    void Use(ShaderID id);
    GLuint Program(ShaderID id) const;

    // Helpers de uniforms (se aplican al shader activo)
    void SetUniform(const char* name, int v);
    void SetUniform(const char* name, float v);
    void SetUniform(const char* name, const glm::vec3& v);
    void SetUniform(const char* name, const glm::vec4& v);
    void SetUniform(const char* name, const glm::mat4& m);
    void SetUniformSampler(const char* name, int unit);

    GLint GetUniformLocation(ShaderID id, const char* name);

    int Count() const { return (int)programs_.size(); }

private:
    static const char* VertPath(ShaderID id);
    static const char* FragPath(ShaderID id);

    bool LoadOne(ShaderID id);
    static GLuint CompileShader(GLenum type, const char* src);
    static GLuint LinkProgram(GLuint vs, GLuint fs);

    std::unordered_map<ShaderID, GLuint> programs_;
    std::unordered_map<ShaderID, std::unordered_map<std::string, GLint>> uniformCache_;
    std::string glslDir_;
    ShaderID current_ = VS_M4X4_FOG_COLOR_UV0;
};