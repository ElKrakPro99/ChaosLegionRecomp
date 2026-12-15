#version 330 core
// vs_06_0x0061c188.asm — env obj (no skinned)
// Salida:
//   oD0 = color material * color luz
//   vNormal = normal object space (v1)
//   vLightDir = dirección luz object space (c08)
//   oT0 = UV base (v2)

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;   // ← vec3, NO vec2
layout(location = 2) in vec2 aUV0;

uniform mat4 uMVProj;         // c16
uniform vec4 uColor;          // c04 (diffuse material)
uniform vec4 uLightColor;     // c09 (color de luz)
uniform vec4 uLightDir;       // c08 (dirección de luz object space)

out vec4 oD0;
out vec2 oT0;
out vec3 vNormal;
out vec3 vLightDir;

void main() {
    vec4 p = vec4(aPos, 1.0);
    gl_Position = uMVProj * p;

    // oD0 = c04 * c09 (color material * color luz)
    vec4 c = uColor;
    c.rgb *= uLightColor.rgb;
    oD0 = c;

    // oT0 = normal (object space) — se pasa como varying
    vNormal   = aNormal;
    vLightDir = uLightDir.xyz;
    oT0       = aUV0;
}