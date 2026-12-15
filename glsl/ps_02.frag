#version 330 core
// ps_02_0x0062f588.asm — Chrome simple (sin pow)
// Necesita oT0 (base) y oT1 (env) → NO pares con vs_00
// (queda como referencia; para el 1er render usá ps_basic.frag)

uniform sampler2D uTex0;
uniform sampler2D uTex1;

in vec4 oD0;
in vec2 oT0;
in vec2 oT1;

out vec4 fragColor;

void main() {
    vec4 c0 = texture(uTex0, oT0);
    vec4 c1 = texture(uTex1, oT1);
    vec3 n = c0.rgb * 2.0 - 1.0;
    vec3 e = c1.rgb * 2.0 - 1.0;
    float d = clamp(dot(n, e), 0.0, 1.0);
    fragColor.rgb = vec3(d) * c0.rgb * oD0.rgb;
    fragColor.a   = c0.a * oD0.a;
}