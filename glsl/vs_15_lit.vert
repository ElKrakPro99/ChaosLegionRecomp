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