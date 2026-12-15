#version 330 core
// ps_05_0x0062f7f0.asm — Lightmap 4 texturas (3 luces + normal map base)
//
// Entradas:
//   t0 = normal map (RGB = normal packed, A = alpha/opacidad)
//   t1 = lightmap 0 (RGB = dirección de luz packed)
//   t2 = lightmap 1
//   t3 = lightmap 2
//
// Salida:
//   fragColor.rgb = suma de (dot(N,L) * colorLuz) para las 3 luces
//   fragColor.a   = t0.a * c0.a
//
// ⚠️ Este PS solo calcula ILUMINACIÓN. El color base del material
//    se multiplica en otro pass (o viene como uniform). Ver notas abajo.

uniform sampler2D uTex0;   // t0 = normal map base
uniform sampler2D uTex1;   // t1 = lightmap 0
uniform sampler2D uTex2;   // t2 = lightmap 1
uniform sampler2D uTex3;   // t3 = lightmap 2

uniform vec4 uLightColor[3];   // c0, c1, c2 (colores de las 3 luces)
                               // .rgb = color, .a = factor alpha de salida

in vec4 oD0;   // diffuse del VS (color del material)
in vec2 oT0;   // UV base (normal map)
in vec2 oT1;   // UV lightmap 0
in vec2 oT2;   // UV lightmap 1
in vec2 oT3;   // UV lightmap 2

out vec4 fragColor;

// _bx2: [0,1] → [-1,1]  (bias=-1, scale=2)
vec3 bx2(vec3 c) {
    return c * 2.0 - 1.0;
}

void main() {
    vec4 t0 = texture(uTex0, oT0);
    vec4 t1 = texture(uTex1, oT1);
    vec4 t2 = texture(uTex2, oT2);
    vec4 t3 = texture(uTex3, oT3);

    // Normal de la base (del normal map)
    vec3 N = bx2(t0.rgb);

    // 3 luces
    vec3 L0 = bx2(t1.rgb);
    vec3 L1 = bx2(t2.rgb);
    vec3 L2 = bx2(t3.rgb);

    // dot(N,L) saturado a [0,1]
    float d0 = clamp(dot(N, L0), 0.0, 1.0);
    float d1 = clamp(dot(N, L1), 0.0, 1.0);
    float d2 = clamp(dot(N, L2), 0.0, 1.0);

    // Acumular con color de luz
    vec3 rgb = vec3(0.0);
    rgb += d0 * uLightColor[0].rgb;
    rgb += d1 * uLightColor[1].rgb;
    rgb += d2 * uLightColor[2].rgb;

    // ⚠️ NOTA: el PS original NO multiplica por color base ni por oD0.
    //    Solo calcula iluminación. El color del material se aplica
    //    en el pass de render (o el VS lo aporta en v0, que en el
    //    original se multiplica en el PS de la capa base).
    //
    //    Para que Sieg se vea iluminado con su textura base, hay dos
    //    caminos:
    //      (A) Multiplicar por el color base aquí (lo hacemos):
    //          rgb *= t0.rgb  ← pero t0.rgb es la normal, NO el color...
    //      (B) El color base viene del VS (oD0.rgb) → multiplicar:
    //          rgb *= oD0.rgb

    // ── Implementación fiel al original + color base desde oD0 ──
    // oD0 viene del VS: en el material, oD0.rgb = diffuse color.
    fragColor.rgb = rgb * oD0.rgb;
    fragColor.a   = t0.a * uLightColor[0].a;
}