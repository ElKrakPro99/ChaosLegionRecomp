#version 330 core
// Chrome real con env map 2D (ENV_ST01.tga)
// Equivale a ps_06 (texm3x3vspec) de D3D8 pero usando env mapping esférico.
//
// En D3D8:
//   tex t0                → normal (via oT0 del VS)
//   texm3x3vspec t3, t0   → cubemap lookup con normal
//   mul r0, t3, c0        → resultado * color
//
// En GLSL:
//   - normal viene como varying vNormal
//   - env UV = esféricas (atan2, acos) desde normal
//   - sample del env 2D con env UV
//   - multiplicar por color base

uniform sampler2D uEnvMap;      // ← ENV_ST01.tga (2D)
uniform sampler2D uTex0;        // ← textura base (TGA de Sieg)
uniform vec4      uLightColor;

in vec4 oD0;
in vec2 oT0;
in vec3 vNormal;
in vec3 vLightDir;

out vec4 fragColor;

void main() {
    // Normal en [-1, 1]
    vec3 N = normalize(vNormal);

    // Env mapping esférico (equirect):
    //   u = atan2(N.z, N.x) / (2*PI) + 0.5
    //   v = acos(N.y) / PI
    const float PI = 3.14159265;
    vec2 envUV;
    envUV.x = atan(N.z, N.x) / (2.0 * PI) + 0.5;
    envUV.y = acos(N.y) / PI;

    // Sample del env map (2D)
    vec3 env = texture(uEnvMap, envUV).rgb;

    // Sample de la textura base
    vec4 base = texture(uTex0, oT0);

    // Combinación final:
    //   chrome = base * env * color_luz * diffuse
    // (ajustar según cómo el juego combina — puede ser multiply o add)
    fragColor.rgb = base.rgb * env * uLightColor.rgb * oD0.rgb;
    fragColor.a   = base.a * oD0.a;
}