#version 330 core
// vs_01_0x00611f08.asm
//   vs.1.0
//   m4x4 oPos, v0, c16
//   dp4 oFog.x, v0, c18
//   mov oD0.xyzw, v2.xyzw    ; vertex color, no constante
//   mov oT0.xy, v4.xy

layout(location = 0) in vec3  aPos;
layout(location = 1) in vec4  aColor;
layout(location = 2) in vec2  aUV0;

uniform mat4 uMVProj;
uniform vec4 uFogParams;

out vec4  oD0;
out vec2  oT0;
out float oFog;

void main() {
    vec4 p = vec4(aPos, 1.0);
    gl_Position = uMVProj * p;
    oFog = dot(p, uFogParams);
    oD0  = aColor;
    oT0  = aUV0;
}