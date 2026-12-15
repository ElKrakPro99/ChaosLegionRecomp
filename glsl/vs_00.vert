#version 330 core
layout(location = 0) in vec3 aPos;    // v0
layout(location = 2) in vec2 aUV0;    // ← CAMBIAR 1 → 2

uniform mat4 uMVProj;
uniform vec4 uFogParams;
uniform vec4 uColor;

out vec4  oD0;
out vec2  oT0;
out float oFog;

void main() {
    vec4 p = vec4(aPos, 1.0);
    gl_Position = uMVProj * p;
    oFog = dot(p, uFogParams);
    oD0  = uColor;
    oT0  = aUV0;
}