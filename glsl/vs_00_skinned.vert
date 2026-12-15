#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aWeights;
layout(location = 2) in vec4 aBoneIdx;
layout(location = 3) in vec3 aNormal;
layout(location = 4) in vec2 aUV0;

uniform mat4 uMVProj;
uniform vec4 uFogParams;
uniform vec4 uColor;
uniform vec4 uBoneRows[24]; // c[24..47]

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