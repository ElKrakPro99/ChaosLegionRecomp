# 🎯 Implementación C++ del renderer: empezamos

Ya tenés el 100% del material: 46 shaders en `.asm` + 23 funciones decompiladas + toda la vtable del wrapper. Ahora toca **portarlo a C++/OpenGL**. La clave es hacerlo **data-driven** para no repetir las 4 funciones grandes.

---

## 📁 1. Estructura de archivos del port

```
recomp/src/render/
├── Shaders.h / Shaders.cpp       ← tabla de los 46 shaders + carga GLSL
├── RenderStates.h / .cpp         ← ApplyRenderState() + tabla de estados
├── Renderer.h / .cpp             ← RenderEntity, passes, setup
├── VertexFormat.h                ← formato "fat" unificado
└── glsl/                         ← 46 archivos .glsl traducidos (o generados)
    ├── vs_00.vert
    ├── vs_00_skinned.vert
    ├── ps_00.frag
    └── ...
```

---

## 🧱 2. Vertex format unificado ("fat vertex")

Los shaders SM1.x usan los **mismos registros `v0..v7`** con distinto significado. Lo más simple: un solo `struct Vertex` con todo, y cada shader lee lo que necesita.

```cpp
// VertexFormat.h
#pragma once
#include <glm/glm.hpp>
#include <cstdint>

struct Vertex {
    glm::vec3 pos;         // v0.xyz (siempre)
    float     posW;        // v0.w = 1.0

    glm::vec3 normal;      // v1.xyz (o v1 en skinned? ojo)
    float     _pad0;

    glm::vec4 color;       // v2 (o v1 según shader)

    glm::vec2 uv0;         // Base texture UV  (v2.xy / v4.xy / v6.xy según shader)
    glm::vec2 uv1;         // Lightmap UV / env UV

    glm::vec3 tangent;     // v3 (para tangent-space)
    float     _pad1;
    glm::vec3 bitangent;   // v4
    float     _pad2;
    glm::vec3 binormal;    // v5
    float     _pad3;

    // Skinning (solo en modelos skinned)
    glm::vec4 boneWeights; // v1.xyzw cuando skinned
    glm::vec4 boneIndices; // v2.xyzw cuando skinned (pre-multiplicado *3)
};
// 104 bytes = ~0x68 (cabe en 0x58 del CPC con padding)
```

**Nota clave**: los shaders tienen **asignaciones distintas** de `v0..v7` según el modelo. En tu port, cada modelo `.cpc` va a declarar qué **FVF** tiene (qué atributos existen). Por ejemplo:

| Shader | v0 | v1 | v2 | v3 | v4 | v5 | v6 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `vs_00` (base) | pos | — | uv0 | — | — | — | — |
| `vs_00_alt` (skinned) | pos | weights | boneIdx | — | uv0 | — | — |
| `vs_03` (lightmap) | pos | — | uv0 | tan | btan | norm | — |
| `vs_04` (spec) | pos | — | color | — | uv0 | tan | btan |
| `vs_05` | pos | — | uv0 | tan | btan | norm | — |
| `vs_06` (env obj) | pos | normal | uv0 | — | — | — | — |

En el port, el **vertex loader** del `.cpc` llena el `Vertex` según el FVF que el modelo declare. Cada shader GLSL declara **solo los `in` que usa** — OpenGL permite eso (los atributos no usados son válidos).

---

## 🎨 3. Shader table — enum + carga

```cpp
// Shaders.h
#pragma once
#include <GL/glew.h>
#include <string>
#include <unordered_map>

enum ShaderID : int {
    // ─── Vertex shaders (base) ───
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

    // ─── Vertex shaders (skinned) ───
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
    VS_SHADOW_VOLUME,            // shadowvolume.vsh (archivo, el único que falla en Wine)
    VS_LIT_3LIGHTS,              // vs_15_alt (lit con 3 luces)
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

struct ShaderDef {
    ShaderID    id;
    const char* name;        // nombre legible
    const char* vertPath;    // ruta al .vert (o nullptr si solo PS)
    const char* fragPath;    // ruta al .frag (o nullptr si solo VS)
};

class ShaderManager {
public:
    void Init();
    GLuint Program(ShaderID id) const { return programs_.at(id); }
    void SetUniform(const char* name, ...);   // wrappers tipados

private:
    std::unordered_map<ShaderID, GLuint> programs_;
    std::unordered_map<std::string, GLint> uniformCache_;
};
```

**46 shaders → 46 pares `.vert` + `.frag`** (muchos `.frag` comparten código con `#define`, por ejemplo los 8 PS de chrome). **No hace falta 92 GLSL únicos** — con 10-15 archivos + `#define` alcanza.

---

## 🌐 4. GLSL translation — ejemplos clave

### vs_00 (base) → `glsl/vs_00.vert`

```glsl
// Traducido de vs_00_0x0060fec8.asm:
//   vs.1.0
//   m4x4 oPos, v0, c16
//   dp4 oFog.x, v0, c18
//   mov  oD0.xyzw, c04
//   mov  oT0.xy, v2.xy

#version 330 core

in vec3 aPos;      // v0
in vec2 aUV0;      // v2.xy (Base Texture)

uniform mat4 uMVProj;   // c16
uniform vec4 uFogParams;// c18
uniform vec4 uColor;    // c04

out vec4 oD0;
out vec2 oT0;
out float oFog;

void main() {
    vec4 p = vec4(aPos, 1.0);
    gl_Position = uMVProj * p;
    oFog = dot(p, uFogParams);
    oD0 = uColor;
    oT0 = aUV0;
}
```

### vs_00_alt (skinned) → `glsl/vs_00_skinned.vert`

```glsl
// El bloque de skinning es IDÉNTICO en todos los shaders "alt":
//   mov a0.x, v2.x
//   m4x3 r1, v0, c[a0.x + 24]
//   mul r11, r1, v1.x
//   ... (4 bones)

#version 330 core

in vec3 aPos;         // v0
in vec4 aWeights;     // v1.xyzw (bone weights)
in vec4 aBoneIdx;     // v2.xyzw (bone indices, ya multiplicados * 3 en el loader)
in vec2 aUV0;         // v4.xy (el loader lo mapea al slot correcto)

uniform mat4 uMVProj;   // c16
uniform vec4 uFogParams;// c18
uniform vec4 uColor;    // c04
uniform vec4 uBoneRows[24]; // c[24..47] = 8 bones × 3 rows

out vec4 oD0;
out vec2 oT0;
out float oFog;

vec3 skinPos(vec3 p, vec4 idx, vec4 w) {
    vec3 r = vec3(0.0);
    for (int i = 0; i < 4; i++) {
        int b = int(idx[i]);
        mat4 m = mat4(uBoneRows[b], uBoneRows[b+1], uBoneRows[b+2], vec4(0,0,0,1));
        r += (m * vec4(p, 1.0)).xyz * w[i];
    }
    return r;
}

void main() {
    vec3 skinned = skinPos(aPos, aBoneIdx, aWeights);
    vec4 p = vec4(skinned, 1.0);
    gl_Position = uMVProj * p;
    oFog = dot(p, uFogParams);
    oD0 = uColor;
    oT0 = aUV0;
}
```

### ps_00 (chrome x^16) → `glsl/ps_00.frag`

```glsl
// Traducido de ps_00_0x0062f648.asm:
//   ps.1.1
//   tex t0; tex t1
//   dp3_sat r0, t0_bx2, t1_bx2
//   mul r0,r0,r0  ×4   →  x^16
//   mul r0.rgb, r0, v0
//   +mul r0.a, t0, v0

#version 330 core

uniform sampler2D uTex0;   // t0 = base
uniform sampler2D uTex1;   // t1 = env map

in vec4 oD0;               // v0 (diffuse color)
in vec2 oT0;               // UV base
in vec2 oT1;               // UV env

out vec4 fragColor;

void main() {
    vec4 c0 = texture(uTex0, oT0);
    vec4 c1 = texture(uTex1, oT1);

    // _bx2 = [0,1] → [-1,1]  (bias = -1, scale = 2)
    vec3 n = c0.rgb * 2.0 - 1.0;
    vec3 e = c1.rgb * 2.0 - 1.0;

    float d = clamp(dot(n, e), 0.0, 1.0);
    float f = pow(d, 16.0);         // x^16

    fragColor.rgb = vec3(f) * c0.rgb * oD0.rgb;
    fragColor.a   = c0.a * oD0.a;
}
```

### vs_15_alt (lit 3 luces — el más complejo) → `glsl/vs_15_lit.vert`

```glsl
// vs_15_alt tiene 3 luces con half-vector + specular.
// Traducción directa de:
//   lit r4, r3     ; r4.x = 1, r4.y = max(N·L,0), r4.z = max(N·H,0)^power
//   mov r2, c06    ; ambient
//   mad r2, r4.y, c09, r2   ; r2 = ambient + N·L * lightColor
//   mul r5, r2, c04         ; r5 = diffColor * (ambient + ...)
//   mul r2, r4.z, c09
//   mul r6, r2, c05         ; r6 = specColor * N·H^power * lightColor

#version 330 core

in vec3 aPos;
in vec4 aWeights;
in vec4 aBoneIdx;
in vec3 aNormal;      // v3
in vec2 aUV0;         // v4.xy

uniform mat4 uMVProj;
uniform vec4 uBoneRows[24];

uniform vec4 uColor;       // c04 (diffuse color)
uniform vec4 uSpecColor;   // c05 (specular color)
uniform vec4 uAmbient;     // c06
uniform vec4 uLightDir[3]; // c08, c10, c12
uniform vec4 uLightCol[3]; // c09, c11, c13
uniform vec4 uHalfVec;     // c14 (view dir)

out vec4 oD0;   // diffuse
out vec4 oD1;   // specular
out vec2 oT0;

void main() {
    vec3 p = skinPos(aPos, aBoneIdx, aWeights);
    vec3 n = normalize(skinNormal(aNormal, aBoneIdx, aWeights));

    vec4 diff = vec4(0.0);
    vec4 spec = vec4(0.0);

    for (int i = 0; i < 3; i++) {
        float nl = max(dot(n, uLightDir[i].xyz), 0.0);
        vec3 h = normalize(uLightDir[i].xyz + uHalfVec.xyz);
        float nh = max(dot(n, h), 0.0);
        // "power" viene en lit(), el spec power está en un registro de la VS
        float sp = pow(nh, uSpecPower.x);

        diff += (uAmbient + nl * uLightCol[i]) * uColor;
        spec += (sp * uLightCol[i]) * uSpecColor;
    }

    oD0 = vec4(diff.rgb, uColor.a);
    oD1 = vec4(spec.rgb, uColor.a);
    gl_Position = uMVProj * vec4(p, 1.0);
    oT0 = aUV0;
}
```

---

## 🎛️ 5. Render state table (de `FUN_00432bf0` + `set_render_state_sequences.json`)

```cpp
// RenderStates.h
#pragma once
#include <GL/glew.h>

// Mapeo de D3D8 RenderState → OpenGL
inline void ApplyRenderState(uint32_t state, uint32_t value) {
    switch (state) {
        case 7:   // D3DRS_ZENABLE
            if (value) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
            break;
        case 14:  // D3DRS_ZWRITEENABLE
            glDepthMask(value ? GL_TRUE : GL_FALSE);
            break;
        case 22:  // D3DRS_CULLMODE
            if (value == 1) { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); }
            else if (value == 2) { glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); }
            else glDisable(GL_CULL_FACE);
            break;
        case 27:  // D3DRS_ALPHABLENDENABLE
        case 28:  // D3DRS_SRCBLEND
        case 29:  // D3DRS_DESTBLEND
            // Aquí se maneja el blend mode de D3D8 → GL
            // D3DBLEND_ZERO=1, ONE=2, SRCALPHA=5, INVSRCALPHA=6, ONE_MINUS_DESTCOLOR=10
            break;
        case 137: // D3DRS_LIGHTING
            // Ignorar en GL core (siempre shaders)
            break;
        case 139: // D3DRS_AMBIENT
            // Ambient color; aplicar al uniform del shader actual
            break;
        case 153: // D3DRS_PIXELSHADER
            // En D3D8 activa/desactiva PS; en GL siempre tenemos shader activo
            break;
        // ... ~20 estados en total
    }
}
```

**Tabla de los 4 passes** (traducida de `set_render_state_sequences.json`):

```cpp
// Renderer.cpp
struct RenderStatePair { uint32_t state, value; };

static const RenderStatePair kResetStates[] = {
    {7, 1}, {14, 1}, {16, 1}, {22, 1}, {27, 1}, {28, 1}, {29, 1},
    {137, 0}, {0, 0}, {0, 0},
};

void Renderer::ResetRenderState() {
    for (auto& s : kResetStates) ApplyRenderState(s.state, s.value);
}
```

**Pass 1** (`FUN_004df3b0` decompilado):

```cpp
void Renderer::RenderEffectPass1(const EffectParams& p) {
    glUseProgram(shaderMgr_.Program(p.shaderId));  // DAT_01b8aa28 o aa30

    // Render states
    ApplyRenderState(27, 1);  // alpha blend
    ApplyRenderState(28, 2);  // src = ONE
    ApplyRenderState(29, 2);  // dst = ONE
    ApplyRenderState(14, 0);  // zwrite off
    // ...

    // Uniforms (matrices de VS constantes)
    glUniformMatrix4fv(u_World, 1, GL_FALSE, &p.world[0][0]);
    glUniformMatrix4fv(u_View,  1, GL_FALSE, &p.view[0][0]);
    glUniformMatrix4fv(u_Proj,  1, GL_FALSE, &p.proj[0][0]);

    // Draw
    glBindVertexArray(p.vao);
    glDrawElements(GL_TRIANGLES, p.indexCount, GL_UNSIGNED_SHORT, 0);
}
```

---

## 🚀 6. Plan de implementación (esta semana)

### Día 1-2: Setup mínimo

1. **`VertexFormat.h`** con el struct fat
2. **`Shaders.h/.cpp`** con ShaderManager (loads `.vert`/`.frag` de `glsl/`)
3. **Traducir los 5 shaders más usados**:
   - `vs_00` + `vs_00_skinned`
   - `vs_01`
   - `ps_00` (chrome)
   - `ps_02` (chrome simple)
4. **Compilar y cargar** esos 5 en GL

### Día 3-4: Primer render de Sieg

5. **Extraer los 5 shaders de `p000.cpc`** (modelo de Sieg)
6. **Setup VAO** con el `Vertex` fat
7. **Llamar a `RenderEntity`** simplificado (sin efectos, solo el shader base)
8. **Ver el modelo con chrome en pantalla** 🎯

### Día 5-7: Efectos y passes

9. Traducir los shaders de efecto (`ps_05` lightmaps, `ps_06` cubemap)
10. Implementar `RenderEffectCommon` / `RenderEffectPass1` / `RenderEffectPass2`
11. Portar `RenderEntity` completo

---

## 📋 7. Lo que tenés listo para arrancar

| Pieza | Archivo | Estado |
| :--- | :--- | :---: |
| 46 shaders SM1.x | `~/decompiled/shaders/sources/*.asm` | ✅ |
| 23 funciones decompiladas | `~/decompiled/{shaders,render}/` | ✅ |
| Wrapper vtable | `wrapper_calls.json` | ✅ |
| Render state sequences | `set_render_state_sequences.json` | ✅ |
| Formato CPC | `docs/02-formato_cpc.md` | ✅ |
| Formato PAC | `docs/06-formato_pac.md` | ✅ |
| 5 shaders GLSL de prueba | (a escribir en el port) | 🔜 |

---

## 🎯 Siguiente paso concreto

**Empezá por los 5 GLSL más simples:**

1. `vs_00.vert` (base)
2. `vs_00_skinned.vert` (skinned)
3. `ps_00.frag` (chrome x16)
4. `ps_02.frag` (chrome simple)
5. `vs_01.vert` (vertex color)

**Con esos 5 + el loader del CPC + el Renderer mínimo**, podés ver **Sieg con el shader de chrome en pantalla**. Eso valida toda la cadena: **extractor .cpc → Vertex fat → GLSL → OpenGL → píxeles en pantalla**.

Cuando veas Sieg renderizado, ya tenés la base para portar los 41 shaders restantes y los effects. **Ese es el hito que desbloquea todo**.

¿Querés que **escriba los 5 archivos GLSL completos + el esqueleto del ShaderManager + el Renderer mínimo** en el próximo mensaje, para que los pegues directamente en `recomp/src/render/` y compiles?

Ya veo el estado actual de `01-mapa_motor.md`. Lo que tenés ahí cubre bien el **boot**, **carga de stages**, **entidades**, **VM STG**, **cámara** y **globals**. Pero falta toda la **capa de render** (shaders, wrapper, pases de efecto, render states) que resolvimos en esta sesión. Te propongo agregar **secciones nuevas al final** (no reemplazar las existentes) para mantener lo que ya tenés y sumar lo nuevo.

Pegá esto al final de `docs/01-mapa_motor.md`:

---

```markdown
---

## RENDER — Wrapper D3D8 del motor

El motor NO llama directamente a `d3d8.dll`. Usa un **wrapper propio** (`DAT_00b50d90`) con su propia vtable, cuyos offsets están **desplazados** respecto a D3D8 crudo (típicamente -4 a -8).

### Vtable del wrapper (`DAT_00b50d90`)

| Offset | Método wrapper | Equivalente D3D8 | Args |
| :---: | :--- | :---: | :--- |
| `+0x94` | SetVertexShaderConstant | 0x13C | (reg, ptr, count) |
| `+0xC8` | SetRenderState | 0xCC | (state, value) |
| `+0xE0` | SetTextureStageState | 0xDC | (stage, type, value) |
| `+0xFC` | DrawPrimitive | 0xF8 | (type, startVertex, primCount) |
| `+0x120` | DrawIndexedPrimitive | 0xFC | (type, minIdx, numVerts, startIdx, primCount) |
| `+0x12C` | **CreateVertexShader** | 0x10C | (pFunc, pHandle) |
| `+0x130` | SetPixelShader | 0x144 | (handle) |
| `+0x138` | DeletePixelShader | 0x148 | (handle) |
| `+0x13C` | SetPixelShaderConstant | 0x150 | (reg, ptr, count) |
| `+0x14C` | SetVertexShader | 0x110 | (handle) |
| `+0x154` | SetVertexShaderConstant2 | 0x13C | (reg, ptr, count) — alias |
| `+0x15C` | **CreatePixelShader** | 0x140 | (pFunc, pHandle) |
| `+0x160` | SetIndices | 0x134 | (pIndexData, baseVertex) |
| `+0x168` | DeleteVertexShader | 0x118 | (handle) |
| `+0xC8` | (ver arriba) | | |

**Nota:** `FUN_00562e40` está **mal nombrado** en `~/decompiled/shaders/create_ps/`. Es dual: con `param_4=0` crea **vertex shader** (usa `+0x12C`), con `param_4=1` crea **pixel shader** (usa `+0x15C`).

### Funciones wrapper del motor (wrapper → D3D8 real)

| Dirección | Nombre | Descripción |
| :---: | :--- | :--- |
| `0x0052bed5` | `fopen` wrapper | `CreateFileA` + `CreateFileMappingA` + `MapViewOfFile` (memory-mapped file) |
| `0x0052e49f` | `D3DX8 Shader Assembler` | Ensambla texto SM1.x a bytecode D3D8. Usa **"D3DX8 Shader Assembler Version 0.91"** |
| `0x00526558` | Load file + assemble (VS) | Abre archivo con `FUN_0052bed5`, ensambla con `FUN_0052e49f` |
| `0x005265e4` | Assemble (PS) | Ensambla shader PS inline (sin archivo) |
| `0x00562f10` | **CreateVertexShader** (wrapper) | Abre `c:\lws2mdl\redboots\shader_src\%s` (path del dev), ensambla, crea VS |
| `0x00562e40` | **CreatePixelShader** (wrapper) | Ensambla texto inline desde `.rdata`, crea PS |
| `0x00563010` | **Shader init** | Crea los 46 shaders (1 VS archivo + 36 VS inline + 9 PS inline) |
| `0x00563560` | **Shader destroy** | Libera los 46 handles |
| `0x005694e0` | **RenderScene** | Dispatch por tipo de entidad (switch 1, 2, 3, default) |
| `0x00563a20` | **SetPixelShader** (wrapper) | Activa PS + render state 0x99 (PIXELSHADER) |

---

## RENDER — Pipeline de RenderEntity (`FUN_004dfb10`)

```
RenderEntity(entity, camera, light):
    1. FUN_005671e0  ──► SetupLights (3 luces direccionales)
    2. FUN_005674e0  ──► SetupFog (fog exponencial + color)
    3. FUN_00567620  ──► SetVSConstants (matriz 4×4 a registros 0x100..)
    4. 20+ SetRenderState  ──► ResetRenderState base
    5. Si (uStack_44 & 0x40):
         BLEND additive (glBlendFunc(ONE, ONE), depth mask off)
       Sino:
         BLEND disabled
    6. SetRenderState(0x1C)  ──► alpha test
    7. Branch por effect_type:
       a) local_c4[0] == 0 (normal):
          - FUN_004dfa10  ──► RenderEffectCommon (6 DrawPrimitive)
          - FUN_004df3b0 × 2  ──► EffectPass1
          - DrawPrimitive × 6  ──► malla principal
          - SetPixelShader(main)
          - FUN_004df3b0 × N
       b) local_c4[0] != 0 (alterno):
          - FUN_004dfa10  ──► RenderEffectCommon
          - FUN_004df700 × 5  ──► EffectPass2
          - DrawPrimitive × 6  ──► malla
          - FUN_004df700 × 2
    8. SetRenderState(0x1C, restore)
```

### Funciones del pipeline

| Dirección | Nombre | PS | VS | Draws |
| :---: | :--- | :---: | :---: | :---: |
| `0x004dfa10` | RenderEffectCommon | `DAT_01b8a9e8`/`9f0` | (default) | 6 DrawPrimitive |
| `0x004df3b0` | RenderEffectPass1 | `DAT_01b8aa28`/`aa30` | `DAT_01b8aa90`/`aa98` | DrawIndexedPrimitive |
| `0x004df700` | RenderEffectPass2 | `DAT_01b8aa08`/`aa10` | `DAT_01b8aa90`/`aa98` | DrawIndexedPrimitive |
| `0x00567890` | RenderModel | (shader por slot) | (shader por slot) | 6+ DrawIndexedPrimitive |

### Setup de luces (`FUN_005671e0`)

- Itera `DAT_01b7a688..DAT_01b7a694` (3 luces).
- Si `iStack_100 == 1` (direccional): normaliza dirección.
- Si `iStack_100 != 1` (puntual): usa `-fStack_c0..-fStack_b8`.
- Setea `SetRenderState(0x8B, RGB)` = **D3DRS_AMBIENT (139)**.
- RGB empaquetado como `((R<<8)|G)<<8|B`.

### Setup de fog (`FUN_005674e0`)

- `D3DRS_FOGENABLE` (0x1C=28) → on/off
- `D3DRS_FOGCOLOR` (0x22=34) → color
- `D3DRS_FOGTABLEMODE` (0x23=35) → 0 = vertex fog
- `D3DRS_FOGSTART` (0x24=36), `D3DRS_FOGEND` (0x25=37), `D3DRS_FOGDENSITY` (0x26=38)
- `D3DRS_SHADEMODE` (0x8C=140) → 3 = PHONG

---

## RENDER — Sistema de shaders (46 shaders SM1.x)

**Hallazgo clave:** los shaders **están en el EXE como texto SM1.x inline** en `.rdata`. Excepto `shadowvolume.vsh`, que viene de un archivo con path hardcodeado del desarrollador.

| Tipo | Cantidad | Origen |
| :--- | :---: | :--- |
| Vertex inline (vs.1.0 / vs.1.1) | 36 | texto `.rdata` EXE |
| Pixel inline (ps.1.1 / ps.1.4) | 9 | texto `.rdata` EXE |
| Vertex de archivo | 1 | `c:\lws2mdl\redboots\shader_src\shadowvolume.vsh` (falla en Wine → **sin sombras**) |

### Extracción

Los 46 `.asm` están en `~/decompiled/shaders/sources/`. Se extrajeron con `dump_shader_sources.py` a partir de las direcciones del `FUN_00563010`.

**Familia de shaders:**
- **Chrome** (`ps_00..03`): env mapping con `x^16` hardcodeado
- **Lightmaps** (`ps_05`): 3 lightmaps con `dp3_sat` + `mad`
- **Cubemap** (`ps_06`): `texm3x3vspec` (cubemap D3D8 clásico)
- **Blur/Glow** (`ps_07`): ps.1.4 con `phase` y `branch`
- **Skinning** (todos los `vs_XX_alt`): 4 huesos, `v1`=weights, `v2`=boneIdx(*3), `c[24..47]`=matrices
- **`vs_15_alt`**: 3 luces con half-vector + specular + `lit`
- **`vs_16_alt`**: 3 luces sin specular

### Convención de vértices (SM1.x)

| Registro | Significado en `vs_00` (base) | En `vs_00_alt` (skinned) |
| :---: | :--- | :--- |
| `v0` | posición | posición |
| `v1` | (no usado) | **bone weights** |
| `v2` | UV0 | **bone indices (\*3)** |
| `v3` | (no usado) | normal |
| `v4` | (no usado) | **UV0** (se mueve al slot 4) |
| `v5..v7` | (no usado) | tangent/bitangent/binormal |

**Constantes comunes:**
- `c04` = diffuse color
- `c05` = specular color
- `c06` = ambient color
- `c08..c13` = 3 luces (dirección + color)
- `c14` = half-vector (view dir)
- `c16` = MVP matrix
- `c18` = fog params
- `c20..` = matrices extra

### Estado del shader en Wine

- **36 VS inline + 9 PS inline** → cargan OK (texto en `.rdata`, no requieren archivo) ✅
- **`shadowvolume.vsh`** → falla (`c:\lws2mdl\...` no existe) ❌
  - Consecuencia: **no hay shadow volumes** en tu instalación de Wine
  - El resto de shaders y efectos funcionan igual que el original

---

## RENDER — Render States (44 funciones mapeadas)

De `~/set_render_state_sequences.json`. Mapeo D3D8 → OpenGL:

| D3D8 state | Valor | Equivalente GL |
| :--- | :---: | :--- |
| 7 | 1 | `glEnable(GL_DEPTH_TEST)` |
| 8 | 1 | Z-write (o disable) |
| 14 | 1 | `glDepthMask(GL_TRUE)` |
| 15 | varios | Z-func |
| 19,20,22 | 2 | `glEnable(GL_CULL_FACE); glCullFace(GL_BACK)` |
| 27 | 1 | `glEnable(GL_BLEND)` |
| 28 | 2 | `glBlendFunc(GL_ONE, ...)` |
| 29 | 2 | `... GL_ONE)` |
| 137 | 0 | lighting off (fixed) |
| 139 | 0xFFFFFF | ambient color |
| 153 | 0/1 | pixel shader enable (ignored in GL) |

**Secuencias clave:**

```cpp
// FUN_00432bf0 - ResetRenderState (base)
{ 7, 1 }, { 14, 1 }, { 16, 1 }, { 22, 1 }, { 27, 1 }, { 28, 1 }, { 29, 1 },
{ 137, 0 }, { 0, 0 }

// FUN_0055b220 - Scene/skybox (70 estados)
{ 7, 1 }, { 14, 1 }, { 15, 0 }, { 16, 1 }, { 19, 2 }, { 20, 1 }, { 22, 1 },
{ 23, 4 }, { 25, 8 }, { 26, 1 }, { 27, 0 }, { 28, 0 }, { 29, 0 },
{ 34, 0 }, { 40, 0 }, { 47, 0 }, { 48, 0 }, { 52, 0 }, { 53, 1 }, ...

// FUN_0055ab80 - HUD/UI 2D (27 states, 47 draws)
{ 7, 1 }, { 14, 1 }, { 15, 0 }, { 25, 1..8 }, { 27, 1 }, { 19, 2 }, { 20, 4 },
{ 9, 1 }, { 9, 2 }, { 0, 0 }
```

---

## RENDER — Handles de shader (globals)

| Dirección | Uso |
| :--- | :--- |
| `DAT_01b8a9e8` .. `DAT_01b8a9f0` | Handles PS de EffectCommon (par) |
| `DAT_01b8a9f8` .. `DAT_01b8aa00` | Handles PS (variante) |
| `DAT_01b8aa08` .. `DAT_01b8aa10` | Handles PS de EffectPass2 |
| `DAT_01b8aa18` | Handle PS (variante) |
| `DAT_01b8aa28` .. `DAT_01b8aa30` | Handles PS de EffectPass1 |
| `DAT_01b8aa38` | Handle PS (variante) |
| `DAT_01b8aa40` | Handle VS shadow volume (archivo) |
| `DAT_01b8aa48` .. `DAT_01b8aa50` | Handles PS (variante) |
| `DAT_01b8aa58` .. `DAT_01b8aa60` | Handles PS de Scene (tipo 1) |
| `DAT_01b8aa68` | Handle PS (tipo 2) |
| `DAT_01b8aa70` | Handle PS (tipo 3) |
| `DAT_01b8aa78` .. `DAT_01b8aa80` | Handles PS (default) |
| `DAT_01b8aa8c` .. `DAT_01b8aaac` | Handles VS (varios) |

**Total:** 36 handles de PS + 9 de VS + 1 de VS-shadow = **46 shaders**.

---

## RENDER — Handles de vertex shader (scenes)

| Handle | Uso |
| :---: | :--- |
| `DAT_01b8aa8c` | VS para escena tipo 1 |
| `DAT_01b8aa90` | VS para escenas (base) |
| `DAT_01b8aa94` | VS shadow volume (archivo, falla en Wine) |
| `DAT_01b8aa98` | VS para escenas (alt) |
| `DAT_01b8aa9c` | VS variante |
| `DAT_01b8aaa0` | VS variante |
| `DAT_01b8aaa4` | VS variante |
| `DAT_01b8aaa8` | VS variante (ps1.4?) |
| `DAT_01b8aaac` | VS variante (ps1.4?) |

---

## RENDER — Proyecto C++/OpenGL (estado)

### Estructura de archivos (a crear)

```
recomp/src/render/
├── Shaders.h / Shaders.cpp       ← tabla de 46 shaders + carga GLSL
├── RenderStates.h / .cpp         ← ApplyRenderState() + tabla de estados
├── Renderer.h / .cpp             ← RenderEntity, passes, setup
├── VertexFormat.h                ← formato "fat" unificado
└── glsl/                         ← 46 archivos .glsl traducidos
```

### Vertex format fat

```cpp
struct Vertex {
    glm::vec3 pos;         // v0
    float     posW;        // v0.w
    glm::vec3 normal;      // v1 / v3
    float     _pad0;
    glm::vec4 color;       // v2
    glm::vec2 uv0;         // v2/v4/v6 según shader
    glm::vec2 uv1;         // lightmap/env
    glm::vec3 tangent;     // v3
    float     _pad1;
    glm::vec3 bitangent;   // v4
    float     _pad2;
    glm::vec3 binormal;    // v5
    float     _pad3;
    glm::vec4 boneWeights; // v1 (skinned)
    glm::vec4 boneIndices; // v2 (skinned, *3)
};
```

### GLSL — ejemplo ps_00 (chrome x^16)

```glsl
#version 330 core
uniform sampler2D uTex0;   // t0 base
uniform sampler2D uTex1;   // t1 env
in vec4 oD0;    // v0 diffuse
in vec2 oT0, oT1;
out vec4 fragColor;
void main() {
    vec4 c0 = texture(uTex0, oT0);
    vec4 c1 = texture(uTex1, oT1);
    vec3 n = c0.rgb * 2.0 - 1.0;   // _bx2
    vec3 e = c1.rgb * 2.0 - 1.0;
    float d = clamp(dot(n, e), 0.0, 1.0);
    float f = pow(d, 16.0);         // x^16
    fragColor.rgb = vec3(f) * c0.rgb * oD0.rgb;
    fragColor.a   = c0.a * oD0.a;
}
```

### Estrategia: data-driven + refactor (4× más compacto)

| Original | Equivalente C++ | Líneas |
| :--- | :--- | :---: |
| `FUN_00432bf0` | `Renderer::ResetState()` | ~40 |
| `FUN_005671e0` | `Renderer::SetLights()` | ~80 |
| `FUN_005674e0` | `Renderer::SetFog()` | ~40 |
| `FUN_00567620` | `Renderer::SetVSConst()` | ~20 |
| `FUN_004dfb10` | `Renderer::RenderEntity()` | ~120 |
| `FUN_004dfa10` | `Renderer::RenderEffectCommon()` | ~60 |
| `FUN_004df3b0` | `Renderer::RenderEffectPass1()` | ~80 |
| `FUN_004df700` | `Renderer::RenderEffectPass2()` | ~80 |
| `FUN_00567890` | `Renderer::RenderModel()` | ~150 |
| **Total** | | **~670** |

---

## ARCHIVOS DE TRABAJO — Estado (actualizado)

| Archivo | Contenido |
| :--- | :--- |
| `~/decompiled/shaders/sources/*.asm` | **46 shaders SM1.x** (texto) |
| `~/decompiled/shaders/init/FUN_00563010.c` | Shader init (46 creaciones) |
| `~/decompiled/shaders/manager/FUN_005694e0.c` | RenderScene con shaders |
| `~/decompiled/render/entity/FUN_004dfb10.c` | RenderEntity |
| `~/decompiled/render/effect_pass_1/FUN_004df3b0.c` | Effect pass 1 |
| `~/decompiled/render/effect_pass_2/FUN_004df700.c` | Effect pass 2 |
| `~/decompiled/render/effect_common/FUN_004dfa10.c` | Effect common |
| `~/decompiled/render/model/FUN_00567890.c` | RenderModel |
| `~/decompiled/render/reset_state/FUN_00432bf0.c` | ResetRenderState |
| `~/decompiled/render/lights/FUN_005671e0.c` | SetupLights |
| `~/decompiled/render/fog/FUN_005674e0.c` | SetupFog |
| `~/decompiled/render/vs_constants/FUN_00567620.c` | SetVSConstants |
| `~/decompiled/render/set_ps/FUN_00563a20.c` | SetPixelShader |
| `~/decompiled/render/find_shader_slot/FUN_00562bd0.c` | FindShaderSlot |
| `~/wrapper_calls.json` | 850 calls wrapper |
| `~/set_render_state_sequences.json` | 44 funciones con sus estados |
| `~/shader_activations.json` | 12 funciones × activaciones |
```

---

### 📌 Notas sobre esta actualización

1. **No borré nada de tu archivo original.** Las secciones que tenías (Boot, Carga de Stage, Entidades, VM STG, Cámara, Modelos, Timing, Variables globales) quedan intactas.
2. **Agregué 8 secciones nuevas** sobre render: wrapper vtable, pipeline de RenderEntity, shaders (46), render states, handles, plan C++.
3. **Todo lo nuevo es consistente con tu log `REVERSE_ENGINEERING_LOG.md`** que actualizamos en el turno anterior (secciones 14-16).

### 📋 Estado del documento

| Sección | Estado |
| :--- | :---: |
| Boot y Game Loop | ✅ (existente) |
| Carga de Stage | ✅ (existente) |
| Entidades | ✅ (existente) |
| VM del STG | ✅ (existente) |
| Cámara | ✅ (existente) |
| Modelos y Texturas | ✅ (existente) |
| Timing | ✅ (existente) |
| Variables globales | ✅ (existente) |
| **Wrapper D3D8** | ✅ **NUEVO** |
| **Pipeline RenderEntity** | ✅ **NUEVO** |
| **Sistema de shaders (46)** | ✅ **NUEVO** |
| **Render states (44 func)** | ✅ **NUEVO** |
| **Handles de shader** | ✅ **NUEVO** |
| **Proyecto C++/OpenGL** | ✅ **NUEVO** |
| **Archivos de trabajo** | ✅ **NUEVO** |

Con esto, tu `01-mapa_motor.md` cubre **tanto el motor lógico como el pipeline de render completo**. Cuando quieras, en la próxima sesión arrancamos con la implementación del C++ (los 5 shaders GLSL básicos + `ShaderManager` + `Renderer.cpp` esqueleto).

¿Seguimos con el C++ o preferís primero terminar de mapear algo del motor lógico (como la cámara o la VM del STG)?

la otra parte ya podemos empezar a implemetnar el c++